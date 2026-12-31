#pragma once
#include <typiset/structure.hpp>

namespace typiset {
// Empty revisions are bound explicitly at execution time.
using RevisionBindings = std::map<std::string, std::string>;

struct ContextRequirement {
    std::string name;
    ContentRef ref;
};

struct PlanItem {
    std::string id;
    Selection selection;
    std::string group; // Equal nonempty names pair the selected roots.
    std::vector<std::string> prerequisites;
    std::vector<ContextRequirement> required;
    bool ancestors = true;
    std::string contains; // Literal filter on the selected root.
};

struct ViewGap {
    std::string item, reason;
    ContentRef ref;
    bool operator==(const ViewGap&) const = default;
};

struct PlannedOccurrence {
    size_t item;
    BlockRef origin;
    std::string context; // Empty for the selected range.
    bool root;
};

class PlannedView {
    friend struct ViewPlan;
    std::vector<PlanItem> rules;
    std::vector<std::shared_ptr<const DocumentSnapshot>> sources;
    std::vector<PlannedOccurrence> order;
    std::vector<ViewGap> missing;
    std::vector<bool> incomplete;

  public:
    const auto& occurrences() const& {
        return order;
    }

    const auto& gaps() const& {
        return missing;
    }

    const auto& items() const& {
        return rules;
    }

    void occurrences() const&& = delete;
    void gaps() const&& = delete;
    void items() const&& = delete;

    bool confirmed(size_t item) const {
        return !incomplete.at(item);
    }

    ContentRef reference(size_t occurrence) const;
    ContentRef source_reference(BlockRef block) const;
    std::string
    publish(std::string id, std::string revision, class PublicationReader* reader = nullptr) const;
    const Document& document(size_t source) const&;
    const Document& document(size_t) const&& = delete;
    ResolvedView resolve() const; // Plain-text projection.
    std::vector<std::string> changes_since(const PlannedView& previous) const;
};

struct ViewPlan {
    std::vector<PlanItem> items;
    std::string encode() const;
    static ViewPlan decode(std::string_view);
    PlannedView execute(const DocumentCatalog&, const RevisionBindings& bindings = {}) const;
};
} // namespace typiset
