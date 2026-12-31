#include <typiset/view_plan.hpp>
#include <algorithm>
#include <set>
#include <stdexcept>
#include <tuple>

namespace typiset {
ContentRef PlannedView::reference(size_t occurrence) const {
    const auto [source, block] = order.at(occurrence).origin;
    return sources.at(source)->reference(block);
}

const Document& PlannedView::document(size_t source) const& {
    return sources.at(source)->view().document();
}

ResolvedView PlannedView::resolve() const {
    std::vector<LogicalView> inputs;
    std::vector<BlockRef> refs;
    for (const auto& source : sources) {
        inputs.push_back(source->view());
    }
    for (const auto& entry : order) {
        refs.push_back(entry.origin);
    }
    return {LogicalView::compose(inputs, std::move(refs)), sources};
}

PlannedView ViewPlan::execute(const DocumentCatalog& catalog,
                              const RevisionBindings& bindings) const {
    if (items.size() > 100000) {
        throw Error(ErrorCode::limit, "too many plan items");
    }
    PlannedView result;
    result.rules = items;
    result.incomplete.resize(items.size());
    std::map<std::string, size_t> ids;
    std::map<std::pair<std::string, std::string>, size_t> ranks;
    std::vector<std::vector<size_t>> successors(items.size());
    std::vector<size_t> pending(items.size());
    using Snapshot = std::shared_ptr<const DocumentSnapshot>;
    std::vector<Snapshot> roots(items.size());
    auto bind_revision = [&](ContentRef& ref) {
        if (ref.revision.empty() && bindings.contains(ref.document)) {
            ref.revision = bindings.at(ref.document);
        }
    };
    for (auto& rule : result.rules) {
        bind_revision(rule.selection.ref);
        for (auto& context : rule.required) {
            bind_revision(context.ref);
        }
    }
    auto lookup = [&](const ContentRef& ref, size_t i, std::string reason) -> Snapshot {
        try {
            return catalog.snapshot(ref);
        } catch (const Error& error) {
            if (error.code() != ErrorCode::range) {
                throw;
            }
            result.missing.push_back({items[i].id, std::move(reason), ref});
            result.incomplete[i] = true;
            return {};
        }
    };
    // The first mention of each revision defines its rank across documents.
    using Key = std::tuple<size_t, size_t, size_t>;
    std::vector<Key> keys;
    for (size_t i = 0; i < items.size(); ++i) {
        const auto& item = result.rules[i];
        if (item.id.empty() || !ids.emplace(item.id, i).second) {
            throw Error(ErrorCode::argument, "missing or duplicate plan item: " + item.id);
        }
        auto& root = roots[i];
        root = lookup(item.selection.ref, i, "selection");
        keys.emplace_back(items.size(), 0, i);
        if (!root) {
            continue;
        }
        const auto& ref = item.selection.ref;
        const size_t block = root->resolve(ref);
        auto rank = ranks.emplace(std::make_pair(ref.document, ref.revision), ranks.size());
        keys[i] = {rank.first->second, block, i};
        if (root->view().document().blocks[block].text.find(item.contains) == std::string::npos) {
            root.reset();
        }
    }
    std::set<Key> ready;
    for (size_t i = 0; i < items.size(); ++i) {
        for (const auto& id : items[i].prerequisites) {
            if (!ids.contains(id)) {
                throw Error(ErrorCode::argument, "unknown prerequisite: " + id);
            }
            successors[ids.at(id)].push_back(i);
            ++pending[i];
        }
        if (!pending[i]) {
            ready.insert(keys[i]);
        }
    }
    std::map<const DocumentSnapshot*, size_t> slots;
    size_t remaining = 8 * 1024 * 1024;
    while (!ready.empty()) {
        const auto key = *ready.begin();
        const auto first = std::get<1>(key);
        const auto i = std::get<2>(key);
        ready.erase(ready.begin());
        const auto& item = result.rules[i];
        for (auto next : successors[i]) {
            if (!--pending[next]) {
                ready.insert(keys[next]);
            }
        }
        const auto& root = roots[i];
        if (!root) {
            continue;
        }
        for (const auto& id : item.prerequisites) {
            auto index = ids.at(id);
            if (!roots[index] || result.incomplete[index]) {
                result.incomplete[i] = true;
                result.missing.push_back(
                    {item.id, "prerequisite " + id, result.rules[index].selection.ref});
            }
        }
        auto append = [&, i](const Snapshot& source, size_t block, std::string context, bool main) {
            auto bytes = source->view().document().blocks.at(block).text.size();
            if (result.order.size() >= 100000 || bytes > remaining) {
                throw Error(ErrorCode::limit, "expanded view exceeds budget");
            }
            remaining -= bytes;
            auto [slot, added] = slots.emplace(source.get(), result.sources.size());
            if (added) {
                result.sources.push_back(source);
            }
            result.order.push_back({i, {slot->second, block}, std::move(context), main});
        };
        if (item.ancestors) {
            std::vector<size_t> parents;
            for (auto p = root->extent(first).parent; p; p = root->extent(*p).parent) {
                parents.push_back(*p);
            }
            for (auto it = parents.rbegin(); it != parents.rend(); ++it) {
                append(root, *it, "ancestor", false);
            }
        }
        for (const auto& required : item.required) {
            if (required.name.empty()) {
                throw Error(ErrorCode::argument, "unnamed context for " + item.id);
            }
            if (auto source = lookup(required.ref, i, required.name)) {
                append(source, source->resolve(required.ref), required.name, false);
            }
        }
        size_t end = item.selection.scope == Scope::subtree ? root->extent(first).end : first + 1;
        for (size_t j = first; j < end; ++j) {
            append(root, j, {}, j == first);
        }
    }
    // Follow remaining incoming edges until an actual cycle repeats.
    std::vector<size_t> path;
    std::set<size_t> visited;
    for (size_t i = 0; i < items.size(); ++i) {
        if (!pending[i]) {
            continue;
        }
        while (visited.insert(i).second) {
            path.push_back(i);
            for (const auto& id : items[i].prerequisites) {
                if (pending[ids.at(id)]) {
                    i = ids.at(id);
                    break;
                }
            }
        }
        std::string error = "prerequisite cycle: " + items[i].id;
        for (auto it = path.rbegin(); it != path.rend(); ++it) {
            error += " -> " + items[*it].id;
            if (*it == i) {
                break;
            }
        }
        throw Error(ErrorCode::argument, error);
    }
    return result;
}

std::vector<std::string> PlannedView::changes_since(const PlannedView& previous) const {
    struct State {
        std::string group;
        std::vector<std::tuple<size_t, std::string, ContentRef>> refs;
        std::vector<ViewGap> gaps;
        bool operator==(const State&) const = default;
    };

    auto index = [](const PlannedView& view) {
        std::map<std::string, State> states;
        for (const auto& item : view.rules) {
            states[item.id].group = item.group;
        }
        for (size_t i = 0; i < view.order.size(); ++i) {
            const auto& entry = view.order[i];
            states[view.rules[entry.item].id].refs.emplace_back(
                i, entry.context, view.reference(i));
        }
        for (const auto& gap : view.missing) {
            states[gap.item].gaps.push_back(gap);
        }
        return states;
    };
    auto before = index(previous);
    std::vector<std::string> changes;
    for (const auto& [id, state] : index(*this)) {
        if (!before.contains(id) || before.at(id) != state) {
            changes.push_back(id);
        }
        before.erase(id);
    }
    for (const auto& [id, state] : before) {
        changes.push_back(id);
    }
    return changes;
}
} // namespace typiset
