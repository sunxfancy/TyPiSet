#pragma once
#include <string>
#include <vector>

namespace typiset {
struct FrameCache {
    struct Entry {
        std::string raw, compressed;
        unsigned checksum = 0;
    };

    std::vector<Entry> entries;
    std::size_t reused = 0;
};
} // namespace typiset
