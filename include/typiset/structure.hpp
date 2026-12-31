#pragma once
#include <typiset/view.hpp>
#include <map>
#include <optional>

namespace typiset {
// Opaque keys supplied by the authoring/import layer, never XML offsets.
struct ContentRef {
    std::string document, revision, node;
    bool operator==(const ContentRef&) const = default;
};

struct NodeExtent {
    std::optional<size_t> parent; // enclosing heading or table, null at root
    size_t end;                   // exclusive, including descendants
};

// Indices are local to one snapshot. Block nodes retain their block indices.
// Inline assets use the owning block plus a slot, fonts use a document slot.
enum class SemanticKind {
    section,
    paragraph,
    author,
    affiliation,
    abstract_text,
    keywords,
    bibliography_entry,
    table,
    table_row,
    figure,
    footnote,
    code,
    formula,
    raster,
    font
};

struct SemanticNode {
    SemanticKind kind;
    std::optional<size_t> parent;
    size_t slot;
    std::vector<size_t> children, outgoing, incoming;
};

enum class RelationKind { link, citation, note, external };

struct SemanticRelation {
    size_t source, link; // source block and index into Block::links (range and target)
    std::optional<size_t> target;
    RelationKind kind;
};

class DocumentSnapshot {
    friend class DocumentCatalog;
    LogicalView original;
    std::string document_id, revision_id;
    std::vector<std::string> keys;
    std::map<std::string, size_t, std::less<>> positions;
    std::vector<NodeExtent> extents;
    std::vector<SemanticNode> nodes;
    std::vector<size_t> roots;
    std::vector<SemanticRelation> edges;
    void index_semantics();

  public:
    DocumentSnapshot(Document document,
                     std::string id,
                     std::string revision,
                     std::vector<std::string> node_keys);

    const LogicalView& view() const& {
        return original;
    }

    const LogicalView& view() const&& = delete;

    const std::string& key(size_t block) const& {
        if (block >= keys.size()) {
            throw Error(ErrorCode::range, "block key out of range");
        }
        return keys[block];
    }

    const std::string& key(size_t) const&& = delete;
    ContentRef reference(size_t block) const;
    size_t resolve(const ContentRef& ref) const;

    std::span<const SemanticNode> semantics() const& {
        return nodes;
    }

    std::span<const SemanticNode> semantics() const&& = delete;

    std::span<const size_t> root_nodes() const& {
        return roots;
    }

    std::span<const size_t> root_nodes() const&& = delete;

    std::span<const SemanticRelation> relations() const& {
        return edges;
    }

    std::span<const SemanticRelation> relations() const&& = delete;

    NodeExtent extent(size_t block) const {
        if (block >= extents.size()) {
            throw Error(ErrorCode::range, "block extent out of range");
        }
        return extents[block];
    }
};

enum class Scope { block, subtree };

struct Selection {
    ContentRef ref;
    Scope scope = Scope::block;
};

// Keep the source mapping alive with the resolved view, including after catalog teardown.
class ResolvedView {
    friend class PlannedView;
    friend class DocumentCatalog;
    LogicalView logical;
    std::vector<std::shared_ptr<const DocumentSnapshot>> sources;

    ResolvedView(LogicalView view, std::vector<std::shared_ptr<const DocumentSnapshot>> inputs)
        : logical(std::move(view)), sources(std::move(inputs)) {}

  public:
    const LogicalView& view() const& {
        return logical;
    }

    const LogicalView& view() const&& = delete;

    ResolvedView select_occurrences(const std::vector<size_t>& positions) const {
        return {logical.select_occurrences(positions), sources};
    }

    ContentRef reference(size_t occurrence) const;
};

class DocumentCatalog {
    using Revision = std::pair<std::string, std::string>;
    std::map<Revision, std::shared_ptr<const DocumentSnapshot>> snapshots;

  public:
    void add(DocumentSnapshot snapshot);
    std::shared_ptr<const DocumentSnapshot> snapshot(const ContentRef& ref) const;
    ResolvedView compose(const std::vector<Selection>& selections) const;
};
} // namespace typiset
