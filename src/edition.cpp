#include <typiset/view_plan.hpp>
#include <typiset/publication.hpp>
#include <algorithm>
#include <iomanip>
#include <set>
#include <sstream>

namespace typiset {
std::string ViewPlan::encode() const {
    std::ostringstream out;
    out << "TYPLAN1\n";
    auto ref = [&](const ContentRef& r) {
        out << std::quoted(r.document) << ' ' << std::quoted(r.revision) << ' '
            << std::quoted(r.node);
    };
    for (const auto& i : items) {
        out << "item " << std::quoted(i.id) << ' ';
        ref(i.selection.ref);
        out << ' ' << (i.selection.scope == Scope::subtree) << ' ' << i.ancestors << ' '
            << std::quoted(i.group) << ' ' << std::quoted(i.contains) << '\n';
        for (const auto& dep : i.prerequisites) {
            out << "after " << std::quoted(dep) << '\n';
        }
        for (const auto& c : i.required) {
            out << "require " << std::quoted(c.name) << ' ';
            ref(c.ref);
            out << '\n';
        }
    }
    return out.str();
}

ViewPlan ViewPlan::decode(std::string_view data) {
    if (data.size() > 8 * 1024 * 1024 || data.find('\0') != data.npos) {
        throw Error(ErrorCode::argument, "invalid plan size or encoding");
    }
    std::istringstream in{std::string(data)};
    ViewPlan result;
    std::string op;
    if (!(in >> op) || op != "TYPLAN1") {
        throw Error(ErrorCode::argument, "expected TYPLAN1");
    }
    auto ref = [&](ContentRef& r) {
        in >> std::quoted(r.document) >> std::quoted(r.revision) >> std::quoted(r.node);
    };
    while (in >> op) {
        if (op == "item" && result.items.size() < 100000) {
            auto& i = result.items.emplace_back();
            bool subtree = false;
            in >> std::quoted(i.id);
            ref(i.selection.ref);
            in >> subtree >> i.ancestors >> std::quoted(i.group) >> std::quoted(i.contains);
            i.selection.scope = subtree ? Scope::subtree : Scope::block;
        } else if (!result.items.empty() && op == "after") {
            in >> std::quoted(result.items.back().prerequisites.emplace_back());
        } else if (!result.items.empty() && op == "require") {
            auto& c = result.items.back().required.emplace_back();
            in >> std::quoted(c.name);
            ref(c.ref);
        } else {
            throw Error(ErrorCode::argument, "invalid plan directive");
        }
        if (!in) {
            throw Error(ErrorCode::argument, "truncated plan directive");
        }
    }
    return result;
}

ContentRef PlannedView::source_reference(BlockRef block) const {
    return sources.at(block.source)->reference(block.block);
}

std::string
PlannedView::publish(std::string id, std::string revision, PublicationReader* reader) const {
    if (order.empty() || !missing.empty() || id.empty() || revision.empty()) {
        throw Error(ErrorCode::argument, "publication needs a complete nonempty plan and identity");
    }
    Document doc;
    doc.profiles = document(order.front().origin.source).profiles;
    DocumentIR ir;
    ir.profiles = doc.profiles;
    ir.nodes.emplace_back().tag = "document";
    ir.nodes.front().attributes.emplace_back("typiset-plan-v1", ViewPlan{rules}.encode());
    using Key = std::pair<size_t, size_t>;
    std::map<std::pair<size_t, std::string>, size_t> destinations;
    std::map<Key, Key> groups;
    for (size_t s = 0; s < sources.size(); ++s) {
        const auto& blocks = document(s).blocks;
        for (size_t b = 0; b < blocks.size();) {
            size_t end = b + std::max(1, blocks[b].component.panel_count);
            if (blocks[b].role == Role::table_head) {
                while (end < blocks.size() && blocks[end].role == Role::table_row) {
                    ++end;
                }
            }
            for (size_t j = b; j < end; ++j) {
                groups[{s, j}] = {b, end};
                const auto& anchor = blocks.at(j).component.anchor;
                if (!anchor.empty()) {
                    destinations[{s, anchor}] = j;
                }
            }
            b = end;
        }
    }
    std::set<Key> included;
    std::set<size_t> imported;
    std::vector<Key> sequence;
    std::map<Key, std::string> anchors;
    size_t bytes = 0;
    auto append = [&](size_t s, size_t b, bool repeat) {
        if (!repeat && included.contains({s, b})) {
            return;
        }
        const auto& input = document(s);
        if (imported.insert(s).second) {
            doc.article |= input.article;
            for (const auto& f : input.fonts) {
                if (std::find(doc.fonts.begin(), doc.fonts.end(), f) == doc.fonts.end()) {
                    if (doc.fonts.size() >= 16) {
                        throw Error(ErrorCode::limit, "edition font limit");
                    }
                    doc.fonts.push_back(f);
                }
            }
        }
        auto [first, end] = groups.at({s, b});
        for (size_t j = first; j < end; ++j) {
            const auto& block = input.blocks.at(j);
            bytes += block.text.size() + block.image.rgb.size();
            for (const auto& formula : block.formulas) {
                bytes += formula.paths.size() + formula.tex.size();
            }
            if (sequence.size() >= 100000 || bytes > 256u * 1024 * 1024) {
                throw Error(ErrorCode::limit, "edition too large");
            }
            sequence.emplace_back(s, j);
            included.emplace(s, j);
            doc.blocks.push_back(block);
            auto& anchor = doc.blocks.back().component.anchor;
            if (!anchor.empty()) {
                auto prefix = anchor.starts_with("fn:")    ? "fn:"
                              : anchor.starts_with("bib:") ? "bib:"
                                                           : "";
                anchor = prefix + std::string("edition-") + std::to_string(sequence.size());
                anchors.try_emplace(Key{s, j}, anchor);
            }
            auto ref = source_reference({s, j});
            auto index = static_cast<unsigned>(ir.nodes.size());
            ir.nodes.front().children.push_back(index);
            auto& node = ir.nodes.emplace_back();
            node.tag = "passage";
            node.text = block.text;
            node.attributes = {
                {"document", ref.document}, {"revision", ref.revision}, {"node", ref.node}};
            if (reader) {
                auto source = reader->source(ref);
                if (!source.ranges.empty()) {
                    node.attributes.emplace_back("file", source.file);
                    node.attributes.emplace_back("ranges", source.ranges);
                }
            }
            ir.flow.push_back({index, "", std::nullopt});
        }
    };
    // Adjacent members of one table/panel group share a single expansion.
    std::optional<Key> previous;
    for (const auto& o : order) {
        auto [s, b] = o.origin;
        auto first = groups.at({s, b}).first;
        if (!previous || previous->first != s || groups.at(*previous).first != first ||
            previous->second >= b) {
            append(s, b, true);
        }
        previous = Key{s, b};
    }
    // Follow internal links transitively. External URLs remain unchanged.
    for (size_t n = 0; n < sequence.size(); ++n) {
        auto [s, b] = sequence[n];
        const auto& links = document(s).blocks.at(b).links;
        for (size_t k = 0; k < links.size(); ++k) {
            auto target = destinations.find({s, links[k].target});
            if (target == destinations.end()) {
                continue;
            }
            append(s, target->second, false);
            doc.blocks[n].links[k].target = anchors.at({s, target->second});
        }
    }
    return encode_book(ir, doc, {.document_id = std::move(id), .revision = std::move(revision)});
}
} // namespace typiset
