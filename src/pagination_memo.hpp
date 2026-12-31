#pragma once
#include "boxes.hpp"
#include <array>
#include <map>

namespace typiset::flow {
// A plan contains no text or PDF positions. Page placement always uses the
// current_ lines, current_ page parity and newly resolved links.
struct PagePlan {
    int capacity = 0;
    size_t inspected = 0;
    std::array<size_t, 4> ends{};
    int balanced_height = 0;
};

struct FlowPlans {
    int columns = 0;
    int top_float_limit = 0;
    bool sequential_columns = false;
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

// A change can insert or delete lines. Before it we can use old_ decisions
// only if every inspected row still matches, including the first that didn't
// fit. After it we resume once a page starts at the same suffix-relative row.
class PaginationPass {
    PaginationMemo* memo_;
    FlowPlans old_;
    FlowPlans* current_ = nullptr;
    size_t prefix_ = 0, suffix_ = 0;

  public:
    PaginationPass(PaginationMemo* state, const VBox& body, int columns) : memo_(state) {
        if (!memo_) {
            return;
        }
        const size_t section = memo_->next++;
        if (body.size() > memo_->remaining / sizeof(RowMetrics)) {
            memo_->sections.erase(section);
            return;
        }
        memo_->remaining -= body.size() * sizeof(RowMetrics);
        current_ = &memo_->sections[section];
        old_ = std::exchange(*current_, FlowPlans{});
        current_->columns = columns;
        current_->top_float_limit = body.top_float_limit;
        current_->sequential_columns = body.sequential_columns;
        current_->geometry = body.metrics();
        if (old_.columns != columns || old_.top_float_limit != body.top_float_limit ||
            old_.sequential_columns != body.sequential_columns) {
            return;
        }
        auto& before = old_.geometry;
        auto& now = current_->geometry;
        size_t n = std::min(before.size(), now.size());
        while (prefix_ < n && before[prefix_] == now[prefix_]) {
            ++prefix_;
        }
        while (suffix_ < n &&
               before[before.size() - 1 - suffix_] == now[now.size() - 1 - suffix_]) {
            ++suffix_;
        }
    }

    const PagePlan* lookup(size_t at, int capacity) const {
        if (!current_ || old_.columns != current_->columns ||
            old_.top_float_limit != current_->top_float_limit ||
            old_.sequential_columns != current_->sequential_columns) {
            return nullptr;
        }
        const size_t left = current_->geometry.size() - at;
        const bool tail = left <= suffix_;
        if (!tail && at >= prefix_) {
            return nullptr;
        }
        const size_t origin = tail ? old_.geometry.size() - left : at;
        auto hit = old_.pages.find(origin);
        if (hit == old_.pages.end() || hit->second.capacity != capacity) {
            return nullptr;
        }
        // Equality at the old_ end is not enough when one document grew.
        if (!tail && origin + hit->second.inspected >= prefix_) {
            return nullptr;
        }
        return &hit->second;
    }

    void save(size_t at, const PagePlan& plan, bool reused, bool stable) {
        if (!memo_) {
            return;
        }
        if (reused) {
            ++memo_->reused;
        } else {
            ++memo_->computed;
        }
        constexpr size_t cost = sizeof(PagePlan) + sizeof(size_t) * 5;
        if (current_ && stable && memo_->remaining >= cost) {
            current_->pages.emplace(at, plan);
            memo_->remaining -= cost;
        }
    }
};
} // namespace typiset::flow
