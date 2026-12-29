#pragma once
#include <algorithm>
#include <typiset/typiset.hpp>
#include <vector>

namespace typiset::flow {
// Horizontal units are 1/1000 pt. Vertical metrics and positioned lines use pt.
inline int line_height(const Appearance& style, int size, int natural) {
    // A requested baseline step may remove leading but must leave room for ink.
    return style.lineHeight < 0 ? natural : std::max(size + 1, style.lineHeight);
}

struct Glue {
    int natural, stretch, shrink;

    double adjustment(int remaining, int count) const {
        if (count == 0) {
            return 0;
        }
        double delta = double(remaining) / count;
        return delta <= stretch && delta >= -shrink ? delta / 1000. : 0;
    }
};

struct Atom {
    int advance;
    bool space = false;
    int penalty = 0;
};

struct HBox {
    int limit, used = 0, spaces = 0;

    bool append(Atom a) {
        if (a.advance > limit - used) {
            return false;
        }
        used += a.advance;
        spaces += a.space;
        return true;
    }
};

// One indivisible vertical item. Children have relative x and baseline y.
struct Box {
    Line line;
    int height;
    int gap;
    bool avoidAfter;
    int rise = 0;
    std::vector<Line> children;
    size_t repeat = 0; // One-based continuation header index.

    // Column-bottom material travels with the first line citing it.
    int noteHeight = 0;
    std::vector<Line> notes;
    int breakBefore = 0; // 1 starts a column, 2 starts a page.
    int after = 0;       // Fold into the next gap, never into the final line's height.

    int extent(bool first) const {
        return height + (first ? 0 : gap);
    }

    void place(std::vector<Line>& page, int x, int top) const {
        auto emit = [&](Line item) {
            item.x += x;
            item.y += top;
            page.push_back(std::move(item));
        };
        if (children.empty()) {
            auto item = line;
            item.y = item.size + rise;
            emit(std::move(item));
        } else {
            for (auto& child : children) {
                emit(child);
            }
        }
    }
};

class VBox {
    std::vector<Box> rows;
    std::vector<Box> headers;

  public:
    void append(Box box) {
        if (!rows.empty()) {
            box.gap = std::max(box.gap, rows.back().after);
        }
        rows.push_back(std::move(box));
    }

    void append_table(std::vector<Box> table, int size, int capacity) {
        if (table.size() < 2) {
            throw std::runtime_error("table needs a data row");
        }
        Box header = table.front();
        int first_height = header.height;
        for (auto& item : header.children) {
            item.anchor.clear();
            item.y += size + 4;
        }
        header.height += size + 4;
        header.children.push_back({0, size, size, "(continued)", Face::italic});
        headers.push_back(std::move(header));
        for (size_t i = 0; i < table.size(); ++i) {
            if (i > 0) {
                if (table[i].height + (i == 1 ? first_height : headers.back().height) > capacity) {
                    throw std::runtime_error("table row group and header exceed column height");
                }
                if (i > 1) {
                    table[i].repeat = headers.size();
                }
            }
            append(std::move(table[i]));
        }
    }

    size_t size() const {
        return rows.size();
    }

    bool page_start(size_t index) const {
        return index < rows.size() && rows[index].breakBefore == 2;
    }

    // Greedily fill one column, backtracking to the latest legal break.
    size_t fit(size_t start, int capacity, bool force) const {
        if (start < rows.size() && rows[start].repeat) {
            capacity -= headers[rows[start].repeat - 1].height;
        }
        size_t end = start;
        size_t legal = start;
        while (end < rows.size()) {
            auto& r = rows[end];
            if (end != start && r.breakBefore) {
                return end;
            }
            capacity -= r.extent(end == start) + r.noteHeight;
            if (capacity < 0) {
                break;
            }
            if (!r.avoidAfter) {
                legal = end + 1;
            }
            ++end;
        }
        if (end == rows.size()) {
            return end;
        }
        return legal == start && force ? end : legal;
    }

    int place(std::vector<Line>& page,
              size_t first,
              size_t end,
              int x,
              int y,
              int bottom,
              int columnWidth) const {
        if (first < end && rows[first].repeat) {
            const auto& header = headers[rows[first].repeat - 1];
            header.place(page, x, y);
            y += header.height;
        }
        for (auto i = first; i < end; i++) {
            auto& r = rows[i];
            y += r.extent(i == first);
            r.place(page, x, y - r.height);
        }
        int height = 0;
        for (auto i = first; i < end; ++i) {
            height += rows[i].noteHeight;
        }
        if (!height) {
            return y;
        }
        int top = bottom - height;
        if (top < y) {
            throw std::runtime_error("footnotes overlap column body");
        }
        // One hairline per column, inside the reserved leading of its first note.
        const auto extent = std::to_string(std::min(64, columnWidth / 3) * 100);
        Line divider{x, top + 3, 1, "", Face::roman};
        divider.runs.push_back({0, .01, "0 0 m " + extent + " 0 l " + extent + " 40 l 0 40 l h f"});
        page.push_back(std::move(divider));
        for (auto i = first; i < end; ++i) {
            for (auto line : rows[i].notes) {
                line.x += x;
                line.y += top;
                page.push_back(std::move(line));
            }
            top += rows[i].noteHeight;
        }
        return bottom;
    }
};

// An overlong unbreakable group occupies its own line and scales as a unit.
// On a nearly full line prefer a relation over a binary operator.
inline std::vector<MathBreak> split(const Formula& f, int available, int size) {
    std::vector<MathBreak> result{{0, 0, 0}};
    auto boundaries = f.breaks;
    boundaries.push_back({f.width, static_cast<int>(f.paths.size()), 0});
    for (size_t start = 0; start < boundaries.size();) {
        HBox h{available * 1000};
        size_t best = start;
        int score = 2147483647;
        for (size_t next = start; next < boundaries.size(); ++next) {
            auto& end = boundaries[next];
            auto prev = next ? boundaries[next - 1].x : 0;
            Atom part{(end.x - prev) * size, false, end.penalty};
            if (!h.append(part)) {
                break;
            }
            int cost = (h.limit - h.used) * 10 / size / 1000 + part.penalty;
            if (cost <= score || next + 1 == boundaries.size()) {
                score = cost;
                best = next;
            }
        }
        result.push_back(boundaries[best]);
        start = best + 1;
    }
    return result;
}
} // namespace typiset::flow
