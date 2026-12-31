#pragma once
#include <string>
#include <unordered_set>

namespace typiset {
// Limit reuse to a watch session. The validator still checks every field
// outside the path on each call, including the offsets into the path.
class OutlineCache {
    std::unordered_set<std::string> paths;
    std::size_t bytes = 0;

  public:
    bool contains(const std::string& path) const {
        return paths.contains(path);
    }

    void remember(const std::string& path) {
        if (bytes + path.size() > 16 * 1024 * 1024 || paths.size() >= 32768) {
            paths.clear();
            bytes = 0;
        }
        paths.insert(path);
        bytes += path.size();
    }
};

class OutlineScope {
    inline static thread_local OutlineCache* active = nullptr;
    OutlineCache* previous = active;

  public:
    explicit OutlineScope(OutlineCache* cache) {
        active = cache;
    }

    ~OutlineScope() {
        active = previous;
    }

    OutlineScope(const OutlineScope&) = delete;
    OutlineScope& operator=(const OutlineScope&) = delete;

    static OutlineCache* current() {
        return active;
    }
};
} // namespace typiset
