#include "book_records.hpp"
#include <zstd.h>
#include <algorithm>
#include <fstream>
#include <list>
#include <sstream>
#include <set>

namespace typiset {
namespace book {
constexpr unsigned header_size = 24, entry_size = 24, max_entries = 1000000;
constexpr std::string_view magic("TYPS\x0f\0\0\0", 8);

void put(std::string& s, uint64_t v, unsigned width = 4) {
    for (unsigned i = 0; i < width; ++i) {
        s.push_back(static_cast<char>(v & 255));
        v >>= 8;
    }
}

unsigned get(std::string_view s, size_t pos) {
    require(pos + 4 <= s.size());
    unsigned v = 0;
    for (int i = 3; i >= 0; --i) {
        v = (v << 8) | static_cast<unsigned char>(s[pos + i]);
    }
    return v;
}

uint64_t offset(std::string_view s, size_t pos) {
    return get(s, pos) | (uint64_t(get(s, pos + 4)) << 32);
}

// Accidental corruption check, not an authenticity guarantee.
unsigned checksum(std::string_view s) {
    unsigned h = 2166136261U;
    for (unsigned char c : s) {
        h = (h ^ c) * 16777619U;
    }
    return h;
}

struct Writer {
    std::string data = std::string(header_size, '\0'), directory;

    unsigned next() const {
        return static_cast<unsigned>(directory.size() / entry_size);
    }

    void append(std::string_view bytes) {
        require(next() < max_entries && !bytes.empty() && bytes.size() <= max_chunk,
                "book chunk exceeds limit");
        const auto begin = data.size();
        data.resize(begin + ZSTD_compressBound(bytes.size()));
        auto n =
            ZSTD_compress(data.data() + begin, data.size() - begin, bytes.data(), bytes.size(), 3);
        require(!ZSTD_isError(n), "Zstd compression failed");
        data.resize(begin + n);
        std::string entry;
        put(entry, next());
        put(entry, begin, 8);
        put(entry, n);
        put(entry, bytes.size());
        put(entry, checksum(entry) ^ checksum(std::string_view(data).substr(begin)));
        directory += entry;
    }

    std::string finish(Manifest& m) {
        Record r;
        m.transfer(r);
        append(r.bytes);
        std::string header(magic);
        put(header, next());
        put(header, data.size(), 8);
        put(header, checksum(header));
        data.replace(0, header.size(), header);
        data += directory;
        return std::move(data);
    }
};

struct Reader {
    std::istream& in;
    BookIO stats{};
    uint64_t directory = 0;
    unsigned count = 0;
    Manifest info;

    std::string read(uint64_t at, size_t size) {
        std::string data(size, '\0');
        require(bool(in.seekg(static_cast<std::streamoff>(at))
                         .read(data.data(), static_cast<std::streamsize>(size))),
                "truncated book");
        stats.bytes_read += size;
        return data;
    }

    std::string chunk(unsigned id, unsigned limit = max_chunk) {
        require(id < count);
        const auto entry = read(directory + uint64_t(id) * entry_size, entry_size);
        const auto at = offset(entry, 4);
        const unsigned n = get(entry, 12);
        const unsigned raw = get(entry, 16);
        require(get(entry, 0) == id && at >= header_size && at < directory && n <= directory - at &&
                    raw > 0 && raw <= limit && n > 0 && n <= ZSTD_compressBound(raw),
                "invalid chunk extent");
        const auto frame = read(at, n);
        require((checksum(std::string_view(entry).substr(0, 20)) ^ checksum(frame)) ==
                    get(entry, 20),
                "book chunk checksum failed");
        require(ZSTD_getFrameContentSize(frame.data(), n) == raw &&
                    ZSTD_findFrameCompressedSize(frame.data(), n) == n,
                "invalid Zstd frame");
        std::string result(raw, '\0');
        require(ZSTD_decompress(result.data(), raw, frame.data(), n) == raw,
                "book decompression failed");
        stats.bytes_expanded += raw;
        ++stats.chunks;
        return result;
    }

    explicit Reader(std::istream& stream) : in(stream) {
        const auto h = read(0, header_size);
        count = get(h, 8);
        directory = offset(h, 12);
        in.seekg(0, std::ios::end);
        const auto end = in.tellg();
        require(end >= 0 && h.starts_with(magic) &&
                    checksum(std::string_view(h).substr(0, 20)) == get(h, 20) && count >= 3 &&
                    count <= max_entries && directory >= header_size &&
                    directory <= uint64_t(end) &&
                    uint64_t(end) - directory == uint64_t(count) * entry_size,
                "invalid book header");
        Record r(chunk(count - 1, 65536));
        info.transfer(r);
        require(info.nodes > 0 && info.nodes <= 200000 && info.lines <= 200000 &&
                info.doc_start == groups(info.nodes) + groups(info.lines) && info.doc_count > 0 &&
                info.doc_count <= 1024);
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
    if (prefix.size() < 12 || !prefix.starts_with(book::magic)) {
        return false;
    }
  // TYPS document version 15 uses the same first eight bytes as the book header.
  // Books store their compressed-chunk count at offset 8; article documents store 0 or 1.
    const unsigned entries = book::get(prefix, 8);
    return entries >= 3 && entries <= book::max_entries;
}

std::string encode_reflow(const Document&, size_t);

std::string encode_book(const DocumentIR& ir, const Document& doc, std::vector<Target> targets) {
    using namespace book;
    validate_ir(ir);
    Manifest m;
    m.profiles = ir.profiles;
    m.nodes = static_cast<unsigned>(ir.nodes.size());
    m.lines = static_cast<unsigned>(ir.flow.size());
    Writer writer;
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
    {
        const auto bytes = encode_reflow(doc, 256 * 1024 * 1024);
        for (size_t at = 0; at < bytes.size(); at += 262144) {
            writer.append(std::string_view(bytes).substr(at, 262144));
        }
    }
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
        auto pages = layout(doc, target);
        m.indexes.push_back(
            {target, writer.next(), static_cast<unsigned>(pages.pages.size()), pages.media});
        for (auto& page : pages.pages) {
            Record r;
            r.page(page);
            writer.append(r.bytes);
        }
    }
    return writer.finish(m);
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
