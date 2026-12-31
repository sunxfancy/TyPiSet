#include <typiset/error.hpp>
#include <typiset/flow.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace typiset::flow {
namespace {
void validate_rect(Rect r) {
    if (r.x < 0 || r.y < 0 || r.width <= 0 || r.height <= 0 || r.width > 20000 ||
        r.x > 20000 - r.width || r.height > 1000000000 || r.y > 1000000000 - r.height) {
        throw Error(ErrorCode::argument, "invalid flow rectangle");
    }
}

// Scan one-point strips. Coalesce identical adjacent runs for rectangular masks.
void strip(std::vector<Rect>& out, int x, int right, int y) {
    if (right <= x) {
        return;
    }
    if (!out.empty()) {
        auto& last = out.back();
        if (last.x == x && last.width == right - x && last.y + last.height == y) {
            ++last.height;
            return;
        }
    }
    out.push_back({x, y, right - x, 1});
}

void polygon(Region& region, std::span<const Point> vertices, bool clip) {
    validate_rect(region.bounds);
    if (vertices.size() < 3 || vertices.size() > 4096) {
        throw Error(ErrorCode::argument, "invalid contour size");
    }
    const auto [x, top, width, height] = region.bounds;
    int first = top + height;
    int last = top;
    for (auto v : vertices) {
        if (v.x < 0 || v.x > 20000 || v.y < 0 || v.y > 1000000000) {
            throw Error(ErrorCode::argument, "invalid contour vertex");
        }
        first = std::min(first, v.y);
        last = std::max(last, v.y);
    }
    first = std::clamp(first, top, top + height);
    last = std::clamp(last, top, top + height);
    if (first >= last || last - first > 20000) {
        if (first >= last && !clip) {
            return;
        }
        if (first >= last) {
            region.exclusions.push_back(region.bounds);
            return;
        }
        throw Error(ErrorCode::argument, "contour exceeds 20000 point scan height");
    }
    std::vector<Rect> out;
    if (clip && first > top) {
        out.push_back({x, top, width, first - top});
    }

    struct Edge {
        double center;
        int lo, hi;
    };

    std::vector<Edge> edges;
    for (int y = first; y < last; ++y) {
        edges.clear();
        for (size_t i = 0; i < vertices.size(); ++i) {
            auto a = vertices[i];
            auto b = vertices[(i + 1) % vertices.size()];
            if (a.y > b.y) {
                std::swap(a, b);
            }
            if (y < a.y || y >= b.y) {
                continue;
            }
            // Exact rational bounds at both strip edges, including steep slopes.
            const int64_t dy = b.y - a.y;
            const int64_t dx = b.x - a.x;
            const auto u = a.x * dy + (y - a.y) * dx;
            const auto v = u + dx;
            edges.push_back({double(u + v) / double(dy),
                             int(std::min(u, v) / dy),
                             int((std::max(u, v) + dy - 1) / dy)});
        }
        std::ranges::sort(edges, {}, &Edge::center);
        int cursor = x;
        for (size_t i = 0; i + 1 < edges.size(); i += 2) {
            auto l = edges[i];
            auto r = edges[i + 1];
            if (clip) {
                const int left = std::clamp(l.hi, x, x + width);
                const int right = std::clamp(r.lo, x, x + width);
                if (right <= left) {
                    continue;
                }
                strip(out, cursor, left, y);
                cursor = right;
            } else {
                strip(out, std::max(x, l.lo), std::min(x + width, r.hi), y);
            }
        }
        if (clip) {
            strip(out, cursor, x + width, y);
        }
    }
    if (clip && last < top + height) {
        out.push_back({x, last, width, top + height - last});
    }
    region.exclusions.insert(region.exclusions.end(), out.begin(), out.end());
}
} // namespace

void Region::exclude_polygon(std::span<const Point> v) {
    polygon(*this, v, false);
}

void Region::clip_polygon(std::span<const Point> v) {
    polygon(*this, v, true);
}

void Region::exclude_ellipse(Rect r) {
    validate_rect(r);
    if (r.height > 20000) {
        throw Error(ErrorCode::argument, "ellipse exceeds scan height");
    }
    const double rx = r.width / 2.;
    const double ry = r.height / 2.;
    for (int i = 0; i < r.height; ++i) {
        const double d = std::max(0., std::abs(i + .5 - ry) - .5) / ry;
        const int inset = int(std::floor(rx * (1 - std::sqrt(1 - d * d))));
        strip(exclusions, r.x + inset, r.x + r.width - inset, r.y + i);
    }
}

void Region::exclude_mask(Rect r, std::span<const unsigned char> mask) {
    validate_rect(r);
    if (uint64_t(r.width) * r.height != mask.size()) {
        throw Error(ErrorCode::argument, "wrong mask size");
    }
    size_t at = 0;
    for (int y = r.y; y < r.y + r.height; ++y) {
        int start = r.x;
        for (int x = r.x; x < r.x + r.width; ++x) {
            if (!mask[at++]) {
                strip(exclusions, start, x, y);
                start = x + 1;
            }
        }
        strip(exclusions, start, r.x + r.width, y);
    }
}

void RegionCursor::exclude(Rect r) {
    validate_rect(r);
    auto& items = region.exclusions;
    items.insert(std::ranges::lower_bound(items, r.x, {}, &Rect::x), r);
}

std::vector<Region> columns(const Region& area, int count, int gap) {
    const auto [x, y, width, height] = area.bounds;
    validate_rect(area.bounds);
    if (count < 1 || count > width || gap < 0 ||
        (count > 1 && gap > (width - count) / (count - 1))) {
        throw Error(ErrorCode::argument, "columns do not fit region");
    }
    const int measure = (width - gap * (count - 1)) / count;
    std::vector<Region> result;
    result.reserve(count);
    for (int i = 0; i < count; ++i) {
        result.push_back({{x + i * measure + i * gap, y, measure, height}, {}});
    }
    for (const auto& rect : area.exclusions) {
        validate_rect(rect);
        if (rect.y >= y + height || rect.y + rect.height <= y) {
            continue;
        }
        for (auto& region : result) {
            if (rect.x < region.bounds.x + measure && rect.x + rect.width > region.bounds.x) {
                region.exclusions.push_back(rect);
            }
        }
    }
    return result;
}

RegionCursor::RegionCursor(Region area) : region(std::move(area)), y(region.bounds.y) {
    validate_rect(region.bounds);
    for (const auto& rect : region.exclusions) {
        validate_rect(rect);
    }
    std::ranges::sort(region.exclusions, {}, &Rect::x);
}

Rect RegionCursor::widest(int start, int height, int& next) const {
    const auto [x, top, width, depth] = region.bounds;
    int left = x;
    next = top + depth;
    Rect best{x, start, 0, height};
    // Sorted exclusions let overlapping shadows collapse in one scan.
    for (const auto& r : region.exclusions) {
        if (r.x >= x + width) {
            break;
        }
        if (r.x + r.width <= x || r.y >= start + height || r.y + r.height <= start) {
            continue;
        }
        if (r.x - left > best.width) {
            best = {left, start, r.x - left, height};
        }
        left = std::max(left, r.x + r.width);
        next = std::min(next, r.y + r.height);
    }
    if (x + width - left > best.width) {
        best = {left, start, x + width - left, height};
    }
    return best;
}

Rect RegionCursor::band(int top, int height) const {
    const auto r = region.bounds;
    if (height <= 0 || top < r.y || top > r.y + r.height - height) {
        throw Error(ErrorCode::argument, "band outside region");
    }
    int next;
    return widest(top, height, next);
}

std::optional<Rect> RegionCursor::probe(int height, int minimum_width, int gap) const {
    if (height <= 0 || minimum_width <= 0 || gap < 0) {
        throw Error(ErrorCode::argument, "invalid line band");
    }
    const auto [x, top, width, depth] = region.bounds;
    const int bottom = top + depth;
    if (minimum_width > width || height > bottom - y || (y != top && gap > bottom - y - height)) {
        return std::nullopt;
    }
    int start = y + (y == top ? 0 : gap);
    while (start <= bottom - height) {
        int next;
        const auto best = widest(start, height, next);
        if (best.width >= minimum_width) {
            return best;
        }
        // Moving down cannot create space until an intersecting obstacle ends.
        start = next;
    }
    return std::nullopt;
}

std::optional<Rect> RegionCursor::take(int height, int minimum_width, int gap) {
    auto slot = probe(height, minimum_width, gap);
    if (slot) {
        y = slot->y + slot->height;
    }
    return slot;
}
} // namespace typiset::flow
