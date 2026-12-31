#pragma once
#include "boxes.hpp"
#include <array>
#include <map>

namespace typiset::flow {
// A plan contains no text or PDF positions. Page placement always uses the
// current lines, current page parity and newly resolved links.
struct PagePlan {
    int capacity = 0;
    size_t inspected = 0;
    std::array<size_t, 4> ends{};
    int balancedHeight = 0;
};

struct FlowPlans {
    int columns = 0;
    int topFloatLimit = 0;
    bool sequentialColumns = false;
    std::vector<RowMetrics> geometry;
    std::map<size_t, PagePlan> pages;
};

struct PaginationMemo {
    std::map<size_t, FlowPlans> sections;
    size_t reused = 0, computed = 0, next = 0, remaining = 0;

    void begin(size_t budget) {
        remaining = budget;
        reused = computed = next = 0;
    }
};

// A change can insert or delete lines. Before it we can use old decisions
// only if every inspected row still matches, including the first that didn't
// fit. After it we resume once a page starts at the same suffix-relative row.
class PaginationPass {
    PaginationMemo* memo;
    FlowPlans old;
    FlowPlans* current = nullptr;
    size_t prefix = 0, suffix = 0;

  public:
    PaginationPass(PaginationMemo* state, const VBox& body, int columns) : memo(state) {
        if (!memo) {
            return;
        }
        const size_t section = memo->next++;
        if (body.size() > memo->remaining / sizeof(RowMetrics)) {
            memo->sections.erase(section);
            return;
        }
        memo->remaining -= body.size() * sizeof(RowMetrics);
        current = &memo->sections[section];
        old = std::exchange(*current, FlowPlans{});
        current->columns = columns;
        current->topFloatLimit = body.topFloatLimit;
        current->sequentialColumns = body.sequentialColumns;
        current->geometry = body.metrics();
        if (old.columns != columns || old.topFloatLimit != body.topFloatLimit ||
            old.sequentialColumns != body.sequentialColumns) {
            return;
        }
        auto& before = old.geometry;
        auto& now = current->geometry;
        size_t n = std::min(before.size(), now.size());
        while (prefix < n && before[prefix] == now[prefix]) {
            ++prefix;
        }
        while (suffix < n && before[before.size() - 1 - suffix] == now[now.size() - 1 - suffix]) {
            ++suffix;
        }
    }

    const PagePlan* lookup(size_t at, int capacity) const {
        if (!current || old.columns != current->columns || old.topFloatLimit != current->topFloatLimit ||
            old.sequentialColumns != current->sequentialColumns) {
            return nullptr;
        }
        const size_t left = current->geometry.size() - at;
        const bool tail = left <= suffix;
        if (!tail && at >= prefix) {
            return nullptr;
        }
        const size_t origin = tail ? old.geometry.size() - left : at;
        auto hit = old.pages.find(origin);
        if (hit == old.pages.end() || hit->second.capacity != capacity) {
            return nullptr;
        }
        // Equality at the old end is not enough when one document grew.
        if (!tail && origin + hit->second.inspected >= prefix) {
            return nullptr;
        }
        return &hit->second;
    }

    void save(size_t at, const PagePlan& plan, bool reused, bool stable) {
        if (!memo) {
            return;
        }
        if (reused) {
            ++memo->reused;
        } else {
            ++memo->computed;
        }
        constexpr size_t cost = sizeof(PagePlan) + sizeof(size_t) * 5;
        if (current && stable && memo->remaining >= cost) {
            current->pages.emplace(at, plan);
            memo->remaining -= cost;
        }
    }
};
} // namespace typiset::flow
