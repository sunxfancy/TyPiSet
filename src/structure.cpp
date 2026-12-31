#include <typiset/error.hpp>
#include "document_limits.hpp"
#include <typiset/structure.hpp>
#include <stdexcept>

namespace typiset {
DocumentSnapshot::DocumentSnapshot(Document document,
                                   std::string id,
                                   std::string revision,
                                   std::vector<std::string> node_keys)
    : original(std::move(document)), document_id(std::move(id)), revision_id(std::move(revision)),
      keys(std::move(node_keys)) {
    if (document_id.empty() || revision_id.empty() || keys.size() != original.size()) {
        throw Error(ErrorCode::argument,
                    "expected document and revision IDs and one key per block");
    }
    const auto& blocks = original.document().blocks;
    std::vector<size_t> headings;
    extents.reserve(keys.size());
    for (size_t i = 0; i < keys.size(); ++i) {
        if (keys[i].empty() || !positions.emplace(keys[i], i).second) {
            throw Error(ErrorCode::argument, "empty or duplicate node key");
        }
        const auto level = blocks[i].level;
        while (level && !headings.empty() && blocks[headings.back()].level >= level) {
            extents[headings.back()].end = i;
            headings.pop_back();
        }
        NodeExtent node{std::nullopt, level ? keys.size() : i + 1};
        if (!headings.empty()) {
            node.parent = headings.back();
        }
        if (blocks[i].role == Role::table_row) {
            const auto table =
                blocks[i - 1].role == Role::table_head ? i - 1 : extents.back().parent.value();
            node.parent = table;
            extents[table].end = i + 1;
        }
        extents.push_back(node);
        if (level) {
            headings.push_back(i);
        }
    }
    index_semantics();
}

static SemanticKind classify(const Block& block) {
    using K = SemanticKind;
    switch (block.role) {
    case Role::author:
        return K::author;
    case Role::affiliation:
        return K::affiliation;
    case Role::abstract:
        return K::abstract_text;
    case Role::keywords:
        return K::keywords;
    case Role::reference:
        return K::bibliography_entry;
    case Role::table_head:
        return K::table;
    case Role::table_row:
        return K::table_row;
    case Role::figure:
        return K::figure;
    case Role::footnote:
        return K::footnote;
    case Role::normal:
        if (block.level) {
            return K::section;
        }
        return block.component.style == NodeStyle::code ? K::code : K::paragraph;
    }
    throw Error(ErrorCode::internal, "unknown semantic role");
}

void DocumentSnapshot::index_semantics() {
    const auto& doc = original.document();
    std::map<std::string_view, size_t> anchors;
    nodes.reserve(doc.blocks.size());
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        const auto& b = doc.blocks[i];
        nodes.push_back({classify(b), extents[i].parent, i});
        if (!b.component.anchor.empty()) {
            anchors.emplace(b.component.anchor, i);
        }
    }
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        const auto& b = doc.blocks[i];
        const auto parent = nodes[i].parent;
        (parent ? nodes[*parent].children : roots).push_back(i);
        auto asset = [&](SemanticKind kind, size_t slot) {
            nodes[i].children.push_back(nodes.size());
            nodes.push_back({kind, i, slot});
        };
        for (size_t j = 0; j < b.formulas.size(); ++j) {
            asset(SemanticKind::formula, j);
        }
        if (b.role == Role::figure) {
            asset(SemanticKind::raster, 0);
        }
        for (size_t j = 0; j < b.links.size(); ++j) {
            SemanticRelation edge{i, j, std::nullopt, RelationKind::external};
            if (auto it = anchors.find(b.links[j].target); it != anchors.end()) {
                edge.target = it->second;
                auto& dest = nodes[it->second];
                edge.kind = RelationKind::link;
                if (dest.kind == SemanticKind::footnote) {
                    edge.kind = RelationKind::note;
                }
                if (dest.kind == SemanticKind::bibliography_entry) {
                    edge.kind = RelationKind::citation;
                }
                dest.incoming.push_back(edges.size());
            }
            nodes[i].outgoing.push_back(edges.size());
            edges.push_back(edge);
        }
    }
    for (size_t i = 0; i < doc.fonts.size(); ++i) {
        roots.push_back(nodes.size());
        nodes.push_back({SemanticKind::font, std::nullopt, i});
    }
}

ContentRef DocumentSnapshot::reference(size_t block) const {
    return {document_id, revision_id, key(block)};
}

size_t DocumentSnapshot::resolve(const ContentRef& ref) const {
    if (ref.document != document_id || ref.revision != revision_id) {
        throw Error(ErrorCode::range, "reference belongs to a different document revision");
    }
    const auto found = positions.find(ref.node);
    if (found == positions.end()) {
        throw Error(ErrorCode::range, "unknown node: " + ref.node);
    }
    return found->second;
}

ContentRef ResolvedView::reference(size_t occurrence) const {
    const auto ref = logical.origin(occurrence);
    return sources.at(ref.source)->reference(ref.block);
}

void DocumentCatalog::add(DocumentSnapshot snapshot) {
    Revision key{snapshot.document_id, snapshot.revision_id};
    if (!snapshots
             .emplace(std::move(key), std::make_shared<const DocumentSnapshot>(std::move(snapshot)))
             .second) {
        throw Error(ErrorCode::argument, "duplicate document revision");
    }
}

std::shared_ptr<const DocumentSnapshot> DocumentCatalog::snapshot(const ContentRef& ref) const {
    const auto found = snapshots.find({ref.document, ref.revision});
    if (found == snapshots.end()) {
        throw Error(ErrorCode::range, "unknown revision: " + ref.document + "@" + ref.revision);
    }
    const auto& result = found->second;
    result->resolve(ref);
    return result;
}

ResolvedView DocumentCatalog::compose(const std::vector<Selection>& selections) const {
    std::vector<std::shared_ptr<const DocumentSnapshot>> sources;
    std::map<const DocumentSnapshot*, size_t> slots;
    std::vector<LogicalView> inputs;
    std::vector<BlockRef> order;
    for (const auto& selection : selections) {
        const auto& ref = selection.ref;
        const auto snapshot = this->snapshot(ref);
        const auto first = snapshot->resolve(ref);
        const auto end =
            selection.scope == Scope::subtree ? snapshot->extent(first).end : first + 1;
        if (end - first > limits::kBlocks - order.size()) {
            throw Error(ErrorCode::argument, "expanded selection exceeds view block budget");
        }
        auto [slot, added] = slots.emplace(snapshot.get(), sources.size());
        if (added) {
            sources.push_back(snapshot);
            inputs.push_back(snapshot->view());
        }
        for (size_t i = first; i < end; ++i) {
            order.push_back({slot->second, i});
        }
    }
    return {LogicalView::compose(inputs, std::move(order)), std::move(sources)};
}
} // namespace typiset
