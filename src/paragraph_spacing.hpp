#pragma once
#include <algorithm>
#include <cstdint>

namespace typiset::flow {
// Round cumulative shares so individual rounding never overflows.
class ParagraphSpacing {
    int capacity = 0, used = 0, extra = 0;

  public:
    void add(int room) {
        capacity += room;
    }

    void distribute(int remaining, bool requireFullFit = false) {
        if (requireFullFit && remaining > capacity) {
            return;
        }
        extra = std::clamp(remaining, 0, capacity);
    }

    int offset(int room) {
        used += room;
        return capacity ? int(std::int64_t(extra) * used / capacity) : 0;
    }
};
} // namespace typiset::flow
