#include "book_cache.hpp"
#include "book_frames.hpp"
#include <algorithm>
#include <fstream>
#include <list>
#include <sstream>
#include <set>

namespace typiset {
namespace book {
struct Writer : FrameWriter {
    std::string finish(Manifest& m) {
        Record r;
        m.transfer(r);
        append(r.bytes);
        return seal(current);
    }
};

struct Reader : FrameReader {
    Manifest info;

    explicit Reader(std::istream& stream) : FrameReader(stream, {magic, current}) {
        require(count >= 3, "invalid book header");
        Record r(chunk(count - 1, 65536));
        info.transfer(r);
        require(info.nodes > 0 && info.nodes <= 200000 && info.lines <= 200000 &&
                info.doc_start == groups(info.nodes) + groups(info.lines) && info.doc_count > 0 &&
                info.doc_count <= (format == current ? max_entries : 1024));
        unsigned next = info.doc_start + info.doc_count;
        if (info.fonts) {
            require(info.fonts == next);
            ++next;
        }
        std::set<std::pair<int, int>> targets;
        for (const auto& i : info.indexes) {
            const auto [w, hgt] = i.target;
            require(w >= 120 && w <= 20000 && hgt >= 120 && hgt <= 20000 &&
                    targets.emplace(w, hgt).second && i.first == next && i.count > 0 &&
                    i.count <= max_entries);
            next += i.count;
        }
        require(next == count - 1 && !info.indexes.empty(), "invalid page index");
    }

    Document document() {
        if (format == current)
            return read_publication(*this, info.doc_start + info.doc_count - 1);
        std::string bytes;
        for (unsigned i = 0; i < info.doc_count; ++i) {
            bytes += chunk(info.doc_start + i, 262144);
        }
        require(!is_book(bytes), "nested TYPS book");
        return decode(bytes);
    }

    std::vector<FlowLine> lines(unsigned group) {
        Record r(chunk(groups(info.nodes) + group));
        std::vector<FlowLine> result(std::min(group_size, info.lines - group * group_size));
        for (auto& line : result) {
            r.flow(line);
            require(line.node < info.nodes, "invalid flow node");
        }
        r.finish();
        return result;
    }

    std::vector<XmlNode> nodes(unsigned group) {
        Record r(chunk(group));
        std::vector<XmlNode> result(std::min(group_size, info.nodes - group * group_size));
        for (auto& node : result) {
            r.node(node);
            require(node.parent < info.nodes && !node.tag.empty());
            for (auto child : node.children) {
                require(child < info.nodes);
            }
        }
        r.finish();
        return result;
    }
};
} // namespace book

void validate_ir(const DocumentIR& ir) {
    if (ir.nodes.empty() || ir.nodes.size() > 200000 || ir.nodes[0].tag != "document" ||
        ir.nodes[0].parent || ir.flow.size() > 200000) {
        throw std::runtime_error("invalid IR root or count");
    }
    std::vector<bool> seen(ir.nodes.size());
    seen[0] = true;
    size_t count = 0;
    for (size_t i = 0; i < ir.nodes.size(); ++i) {
        const auto& node = ir.nodes[i];
        count += node.css.wire_rule_count();
        if (!seen[i] || node.tag.empty() || node.css.wire_rule_count() > 256 || count > 262144) {
            throw std::runtime_error("invalid IR node or rule count");
        }
        node.css.validate_style();
        for (auto child : node.children) {
            if (child <= i || child >= seen.size() || seen[child] || ir.nodes[child].parent != i) {
                throw std::runtime_error("invalid IR child");
            }
            seen[child] = true;
        }
    }
    size_t remaining = 16 * 1024 * 1024;
    for (const auto& line : ir.flow) {
        if (line.node >= ir.nodes.size() || ir.nodes[line.node].inline_element) {
            throw std::runtime_error("invalid IR flow node");
        }
        for (const auto* part : {&line.prefix, &line.content(ir.nodes)}) {
            if (part->size() > remaining || part->find_first_of("\r\n") != part->npos ||
                part->find('\0') != part->npos) {
                throw std::runtime_error("invalid IR flow content");
            }
            remaining -= part->size();
        }
    }
}

bool is_book(std::string_view prefix) {
    if (prefix.size() < 12 ||
        (!prefix.starts_with(book::magic) && !prefix.starts_with(book::current))) {
        return false;
    }
    // TYPS document versions 15 and 17 use the same first eight bytes as the book header.
    // Books store their compressed-chunk count at offset 8; article documents store 0 or 1.
    const unsigned entries = book::get(prefix, 8);
    return entries >= 3 && entries <= book::max_entries;
}

static std::string write_book(BookCache* cache,
                              const DocumentIR& ir,
                              const Document& doc,
                              std::vector<Target> targets,
                              std::string id,
                              std::string revision) {
    using namespace book;
    validate_ir(ir);
    Manifest m;
    m.profiles = ir.profiles;
    m.nodes = static_cast<unsigned>(ir.nodes.size());
    m.lines = static_cast<unsigned>(ir.flow.size());
    Writer writer;
    writer.cache = cache ? &cache->frames : nullptr;
    size_t ir_bytes = 0;
    for (unsigned start = 0; start < m.nodes; start += group_size) {
        Record r;
        for (unsigned i = start; i < std::min(m.nodes, start + group_size); ++i) {
            auto n = ir.nodes[i];
            r.node(n);
        }
        ir_bytes += r.bytes.size();
        require(ir_bytes <= 128 * 1024 * 1024, "oversized book IR");
        writer.append(r.bytes);
    }
    for (unsigned start = 0; start < m.lines; start += group_size) {
        Record r;
        for (unsigned i = start; i < std::min(m.lines, start + group_size); ++i) {
            auto line = ir.flow[i];
            r.flow(line);
        }
        ir_bytes += r.bytes.size();
        require(ir_bytes <= 128 * 1024 * 1024, "oversized book IR");
        writer.append(r.bytes);
    }
    m.doc_start = writer.next();
    append_publication(writer, ir, doc, std::move(id), std::move(revision));
    m.doc_count = writer.next() - m.doc_start;
    if (!doc.fonts.empty()) {
        m.fonts = writer.next();
        Document fonts;
        fonts.blocks.push_back({0, "."});
        fonts.fonts = doc.fonts;
        writer.append(encode(fonts));
    }
    if (targets.empty()) {
        for (const auto& p : doc.profiles) {
            targets.push_back(p.target);
        }
        if (targets.empty()) {
            targets.push_back({595, 842});
        }
    }
    require(targets.size() <= 256);
    for (auto target : targets) {
        require(std::ranges::none_of(m.indexes, [&](auto& i) { return i.target == target; }),
                "duplicate index target");
        Layout pages;
        if (cache && cache->session) {
            pages = cache->session->reflow(target);
            cache->reused_measurements += cache->session->reused_paragraphs();
            cache->reused_plans += cache->session->reused_page_plans();
        } else {
            pages = layout(doc, target);
        }
        m.indexes.push_back(
            {target, writer.next(), static_cast<unsigned>(pages.pages.size()), pages.media});
        for (auto& page : pages.pages) {
            Record r;
            r.page(page);
            writer.append(r.bytes);
        }
    }
    auto data = writer.finish(m);
    if (cache) {
        cache->frames = std::move(writer.pending);
    }
    return data;
}

std::string encode_book(const DocumentIR& ir,
                        const Document& doc,
                        std::vector<Target> targets,
                        std::string id,
                        std::string revision) {
    return write_book(nullptr, ir, doc, std::move(targets), std::move(id), std::move(revision));
}

std::string incremental_book(const DocumentIR& ir, Document doc,
                             std::vector<Target> targets, std::string id,
                             std::string revision, BookCache& cache) {
    cache.reused_measurements = 0;
    cache.reused_plans = 0;
    if (!doc.article) {
        cache.session.reset();
        return write_book(&cache, ir, doc, std::move(targets), std::move(id), std::move(revision));
    }

    // All output sizes share one compiled document and one bounded layout budget.
    const auto count = targets.empty() ? std::max<size_t>(1, doc.profiles.size()) : targets.size();
    if (!cache.session || cache.target_count != count) {
        cache.session.emplace(std::move(doc), 32 * 1024 * 1024, count);
        cache.target_count = count;
    } else {
        cache.session->update_document(std::move(doc));
    }
    return write_book(&cache, ir, cache.session->document(), std::move(targets),
                      std::move(id), std::move(revision));
}

struct BookReader::Impl {
    std::ifstream file;
    book::Reader reader;
    std::shared_ptr<const std::vector<FontResource>> fonts;
    // Keep only the last group of each kind during sequential navigation.
    std::optional<unsigned> node_group, flow_group;
    std::vector<XmlNode> nodes;
    std::vector<FlowLine> lines;

    // Cache validated display-list bytes, not Layout copies with duplicate font data.
    // Each page chunk ID is unique across all indexed profiles in this reader.
    struct CachedPage {
        unsigned chunk;
        std::string bytes;
    };

    std::list<CachedPage> recent;
    size_t retained = 0;
    size_t budget = 4 * 1024 * 1024;

    void trim() {
        while (!recent.empty() && (retained > budget || recent.size() > 32)) {
            retained -= recent.back().bytes.size();
            recent.pop_back();
        }
    }

    explicit Impl(const std::filesystem::path& path) : file(path, std::ios::binary), reader(file) {}
};

BookReader::BookReader(const std::filesystem::path& path) : impl(std::make_unique<Impl>(path)) {}

BookReader::~BookReader() = default;
BookReader::BookReader(BookReader&&) noexcept = default;
BookReader& BookReader::operator=(BookReader&&) noexcept = default;

BookIO BookReader::stats() const {
    auto stats = impl->reader.stats;
    stats.cached_pages = impl->recent.size();
    stats.cached_page_bytes = impl->retained;
    return stats;
}

std::vector<PageIndex> BookReader::indexes() const {
    std::vector<PageIndex> out;
    for (auto& index : impl->reader.info.indexes) {
        out.push_back({index.target, index.count});
    }
    return out;
}

unsigned BookReader::node_count() const {
    return impl->reader.info.nodes;
}

unsigned BookReader::flow_count() const {
    return impl->reader.info.lines;
}

XmlNode BookReader::node(NodeId id) {
    book::require(id < node_count(), "node outside book");
    const auto group = id / book::group_size;
    if (impl->node_group != group) {
        impl->nodes = impl->reader.nodes(group);
        impl->node_group = group;
    }
    return impl->nodes.at(id % book::group_size);
}

FlowLine BookReader::flow_line(unsigned index) {
    book::require(index < flow_count(), "line outside book");
    const auto group = index / book::group_size;
    if (impl->flow_group != group) {
        impl->lines = impl->reader.lines(group);
        impl->flow_group = group;
    }
    return impl->lines.at(index % book::group_size);
}

DocumentIR BookReader::ir() {
    using namespace book;
    auto& reader = impl->reader;
    auto& m = reader.info;
    DocumentIR ir;
    ir.profiles = m.profiles;
    ir.nodes.reserve(m.nodes);
    ir.flow.reserve(m.lines);
    const auto start = reader.stats.bytes_expanded;
    for (unsigned i = 0; i < groups(m.nodes); ++i) {
        auto nodes = reader.nodes(i);
        for (auto& n : nodes) {
            ir.nodes.push_back(std::move(n));
        }
        require(reader.stats.bytes_expanded - start <= 128 * 1024 * 1024, "oversized book IR");
    }
    for (unsigned i = 0; i < groups(m.lines); ++i) {
        auto lines = reader.lines(i);
        for (auto& line : lines) {
            ir.flow.push_back(std::move(line));
        }
        require(reader.stats.bytes_expanded - start <= 128 * 1024 * 1024, "oversized book IR");
    }
    validate_ir(ir);
    return ir;
}

Document BookReader::document() {
    return impl->reader.document();
}

void BookReader::set_page_cache_bytes(size_t bytes) {
    impl->budget = bytes;
    impl->trim();
}

Layout BookReader::page(Target t, unsigned number) {
    auto result = shared_page(t, number);
    if (result.shared_fonts) {
        result.fonts = *result.shared_fonts;
        result.shared_fonts.reset();
    }
    return result;
}

Layout BookReader::shared_page(Target t, unsigned number) {
    using namespace book;
    auto& reader = impl->reader;
    auto& m = reader.info;
    for (const auto& idx : m.indexes) {
        if (idx.target != t) {
            continue;
        }
        require(number > 0 && number <= idx.count, "page out of range");
        Layout result{t, {{}}};
        result.media = idx.media;
        const unsigned id = idx.first + number - 1;
        auto& recent = impl->recent;
        auto hit = std::find_if(
            recent.begin(), recent.end(), [id](const auto& p) { return p.chunk == id; });
        const bool cached = hit != recent.end();
        if (cached) {
            recent.splice(recent.begin(), recent, hit);
            ++reader.stats.page_hits;
        }
        Record r = cached ? Record(std::cref(recent.front().bytes)) : Record(reader.chunk(id));
        r.page(result.pages.front());
        r.finish();
        bool uses_fonts = false;
        for (const auto& line : result.pages.front()) {
            for (const auto& run : line.runs) {
                uses_fonts |= run.font >= 0;
            }
        }
        if (uses_fonts) {
            require(m.fonts != 0, "missing page fonts");
            if (!impl->fonts) {
                auto bytes = reader.chunk(m.fonts, 16 * 1024 * 1024);
                require(!is_book(bytes));
                impl->fonts =
                    std::make_shared<const std::vector<FontResource>>(decode(bytes).fonts);
            }
            result.shared_fonts = impl->fonts;
        }
        for (const auto& line : result.pages.front()) {
            for (const auto& run : line.runs) {
                require(run.font < static_cast<int>(result.font_resources().size()),
                        "invalid page font");
            }
        }
        if (!cached && r.bytes.size() <= impl->budget) {
            recent.push_front({id, std::move(r.bytes)});
            impl->retained += recent.front().bytes.size();
            impl->trim();
        }
        return result;
    }
    throw std::runtime_error("target has no page index");
}

Document decode_book_document(const std::string& bytes) {
    std::istringstream stream(bytes);
    return book::Reader(stream).document();
}
} // namespace typiset
