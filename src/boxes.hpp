#pragma once
#include "paragraph_spacing.hpp"
#include <algorithm>
#include <span>
#include <stdexcept>
#include <typiset/typiset.hpp>
#include <vector>

namespace typiset::flow {
// A different frame can satisfy these geometry constraints. Invalid document
// errors must still propagate to the caller.
struct FrameFitError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Horizontal units are 1/1000 pt. Vertical metrics and positioned lines use pt.
inline int line_height(const Appearance& style, int size, int natural, size_t row = 0) {
    if (style.lineHeight <= 0) {
        return natural;
    }
    if (style.lineHeight <= Appearance::fixedLeadingLimit) {
        return std::max(size + 1, style.lineHeight);
    }
    // Round cumulative advances, not each step independently. A 9pt font at
    // 1.2 leading spans exactly 54pt over five intervals, even on an integer grid.
    const int milli = (style.lineHeight - Appearance::fixedLeadingLimit) * size;
    const int phase = static_cast<int>(row % 1000);
    const int step = ((phase + 1) * milli + 500) / 1000 - (phase * milli + 500) / 1000;
    return std::max(size + 1, step);
}

inline int
continuation_indent(const Appearance& style, bool reference, int base, int width, int size) {
    const int requested = style.hangingIndent < 0 ? (reference ? base : 0) : style.hangingIndent;
    return std::min(requested, std::max(0, width - 2 * size));
}

inline bool justify_text(const Block& b, bool centered, bool reference) {
    return b.appearance.alignment == 4 ||
           (!b.appearance.alignment && !centered && !reference && !b.level);
}

inline int padding_or_zero(int value) {
    return value < 0 ? 0 : value;
}

inline int left_inset(const Appearance& style, int width, int extra = 0) {
    const int inset = extra + style.inset + padding_or_zero(style.paddingLeft) + style.borderWidth;
    return std::min(std::max(0, width - 2), std::max(0, inset));
}

inline int right_inset(const Appearance& style, int width) {
    const int inset = style.insetRight + padding_or_zero(style.paddingRight) + style.borderWidth;
    return std::min(std::max(0, width - 2), std::max(0, inset));
}

inline int content_width(const Appearance& style, int width, int extra = 0) {
    const int left = left_inset(style, width, extra);
    return std::max(1, width - left - right_inset(style, std::max(0, width - left)));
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
    size_t foot = 0;   // One-based table foot index.

    // Column-bottom material travels with the first line citing it.
    int placement = 0;
    bool deferred = false;
    // Continuation rows consume only footnote space. At a new column
    // reserve leading for the separator independently of paragraph spacing.
    int continuationGap = 0;
    int noteHeight = 0;
    std::vector<Line> notes;
    int breakBefore = 0; // 1 starts a column, 2 starts a page.
    int after = 0;       // Fold into the next gap, never into the final line's height.

    bool keepNextInGroup = false;
    int noteLeft = 0, noteRight = 0;
    int stretchBefore = 0;
    size_t sourceByte = 0; // Paragraph line start before shaping or hyphenation.

    bool paragraphStart = false, boundedBefore = false, boundedAfter = false;
    int gapMax = 0, preferredGap = 0;
    int afterMin = -1, afterMax = -1;

    bool in_flow() const {
        return !(noteHeight && !height) && (placement == 0 || (placement == 3 && !deferred));
    }

    int extent(bool first) const {
        return height + (first ? 0 : gap);
    }

    void place(std::vector<Line>& page, int x, int top) const {
        auto emit = [&](Line item) {
            if (item.paragraphRow) {
                item.columnOrigin = x;
            }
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

std::vector<Box> reading_lines(const Block&, int width, int size, const std::vector<FontResource>&);

inline bool fits_fresh_column(std::span<const Box> rows, int available) {
    bool prose = false;
    for (const auto& row : rows) {
        available -= row.extent(!prose && row.in_flow()) + row.noteHeight;
        if (available < 0) {
            return false;
        }
        prose |= row.in_flow();
    }
    return true;
}

// Only mark interior boundaries. A heading or break-after keep already
// attached to the final row must survive this pass. The column fitter relaxes
// impossible keeps on a fresh column to guarantee forward progress.
inline void paragraph_breaks(std::vector<Box>& rows, const Appearance& style) {
    for (size_t cut = 1; cut < rows.size(); ++cut) {
        if (cut < static_cast<size_t>(style.orphans) ||
            rows.size() - cut < static_cast<size_t>(style.widows)) {
            rows[cut - 1].avoidAfter = true;
        }
    }
}

struct RowMetrics {
    int height, gap, noteHeight, continuationGap, breakBefore, headerHeight, placement;
    bool avoidAfter;
    bool operator==(const RowMetrics&) const = default;
};

// Width changes create separate bands of column notes on the same physical
// page. Keep indices, since appending more text can reallocate the page.
struct PageFooter {
    int top;
    std::vector<size_t> lines;

    void stack(std::vector<Line>& page, size_t previous, int limit, int bottom) const {
        if (!previous || previous == lines.size()) {
            return;
        }
        // The fitter placed the new band above the old one. Swap their
        // vertical positions without changing the total reserved height.
        for (size_t i = 0; i < lines.size(); ++i) {
            page[lines[i]].y += i < previous ? top - limit : bottom - limit;
        }
    }
};

struct PlacedRow {
    size_t row, limit;
    int top, bottom;
    bool auxiliary;
};

class VBox {
    std::vector<Box> rows;
    std::vector<Box> headers;
    std::vector<Box> feet;
    int pendingBreak = 0;
    mutable size_t inspected = 0;
    mutable bool touchedFloat = false;

  public:
    // Zero leaves the top float count constrained only by available space.
    int topFloatLimit = 0;
    bool justifyColumns = false;
    bool alignTop = false;
    bool sequentialColumns = false;

    std::vector<RowMetrics> metrics() const {
        std::vector<RowMetrics> result;
        result.reserve(rows.size());
        for (const auto& r : rows) {
            result.push_back({r.height,
                              r.gap,
                              r.noteHeight,
                              r.continuationGap,
                              r.breakBefore,
                              (r.repeat ? headers[r.repeat - 1].height : 0) +
                                  (r.foot ? feet[r.foot - 1].height : 0),
                              r.placement,
                              r.avoidAfter});
        }
        return result;
    }

    void begin_page(size_t at) {
        inspected = at;
        touchedFloat = at < rows.size() && rows[at].deferred;
    }

    size_t read_end() const {
        return inspected;
    }

    bool stable_page() const {
        return !touchedFloat;
    }

    void request_break(int kind) {
        pendingBreak = std::max(pendingBreak, kind);
    }

    void group_breaks(size_t first, bool inside, bool after, bool avoid_after) {
        if (first >= rows.size()) {
            return;
        }
        if (inside) {
            for (size_t i = first; i + 1 < rows.size(); ++i) {
                rows[i].keepNextInGroup = true;
            }
        }
        rows.back().keepNextInGroup = after;
        rows.back().avoidAfter |= avoid_after;
    }

    // Resolve environment keeps after packing, before pagination memoization.
    // Forced boundaries split the group. Leave local heading and paragraph
    // constraints intact if the group cannot fit even in a fresh column.
    void resolve_groups(int capacity) {
        for (size_t first = 0; first < rows.size();) {
            size_t end = first + 1;
            while (end < rows.size() && rows[end - 1].keepNextInGroup && !rows[end].breakBefore) {
                ++end;
            }
            if (end > first + 1) {
                int left = capacity - rows[first].continuationGap;
                if (rows[first].repeat) {
                    left -= headers[rows[first].repeat - 1].height;
                }
                if (rows[first].foot) {
                    left -= feet[rows[first].foot - 1].height;
                }
                if (fits_fresh_column(std::span(rows).subspan(first, end - first), left)) {
                    for (auto i = first; i + 1 < end; ++i) {
                        rows[i].avoidAfter = true;
                    }
                }
            }
            first = end;
        }
    }

    void append(Box box) {
        box.breakBefore = std::max(box.breakBefore, std::exchange(pendingBreak, 0));
        if (!rows.empty()) {
            const auto& prev = rows.back();
            // Collapse each bound independently, fitting at the lower bound.
            if (box.paragraphStart || prev.boundedAfter) {
                box.boundedBefore |= prev.boundedAfter;
                if (!box.paragraphStart) {
                    box.paragraphStart = true;
                    box.preferredGap = box.gapMax = box.gap;
                }
                box.gap = std::max(box.gap, prev.afterMin < 0 ? prev.after : prev.afterMin);
                box.preferredGap = std::max(box.preferredGap, prev.after);
                box.gapMax = std::max(box.gapMax, prev.afterMax < 0 ? 2 * prev.after : prev.afterMax);
            } else {
                box.gap = std::max(box.gap, prev.after);
            }
        }
        rows.push_back(std::move(box));
    }

    // Translate once during measurement, including material that is drawn
    // independently of its source row during continuation.
    void inset(int dx, int right) {
        auto shift = [dx, right](Box& row) {
            row.noteLeft = dx;
            row.noteRight = right;
            row.line.x += dx;
            for (auto& line : row.children)
                line.x += dx;
            for (auto& line : row.notes)
                line.x += dx;
        };
        for (auto& row : rows)
            shift(row);
        for (auto& row : headers)
            shift(row);
        for (auto& row : feet)
            shift(row);
    }

    // Assemble a frame-local window. Keep one overflow row for fit() to
    // backtrack over keeps. Header and footer indices belong to the source.
    void append_window(const VBox& source, size_t first, int& remaining, int boundary) {
        const auto headerBase = headers.size(), footBase = feet.size();
        headers.insert(headers.end(), source.headers.begin(), source.headers.end());
        feet.insert(feet.end(), source.feet.begin(), source.feet.end());
        request_break(boundary);
        for (auto i = first; i < source.rows.size() && remaining >= 0; ++i) {
            auto row = source.rows[i];
            if (row.repeat)
                row.repeat += headerBase;
            if (row.foot)
                row.foot += footBase;
            // A lower bound suffices. The fitter includes gaps and repeated material.
            remaining -= row.height + row.noteHeight;
            append(std::move(row));
            if (rows.size() > 1 && rows.back().breakBefore)
                break;
        }
    }

    void append_table(std::vector<Box> table,
                      int size,
                      int capacity,
                      const std::vector<Box>& caption = {}) {
        if (table.size() < 2) {
            throw std::runtime_error("table needs a data row");
        }
        Box header = table.front();
        size_t data = 1;
        Box repeat_header = header;
        if (table.size() > 2 && table[1].continuationGap == -1) {
            repeat_header = table[1];
            repeat_header.continuationGap = 0;
            data = 2;
        }
        Box foot{};
        bool have_foot = false;
        if (!table.empty() && table.back().continuationGap == -2) {
            foot = table.back();
            foot.continuationGap = 0;
            table.pop_back();
            have_foot = true;
        }
        if (table.size() >= 3 && table.back().continuationGap == -3) {
            table.back().continuationGap = 0;
            table[table.size() - 2].keepNextInGroup = true;
        }
        int first_height = header.height;
        int extra = 0;
        std::vector<Line> label;
        if (caption.empty()) {
            label.push_back({0, size, size, "(continued)", Face::italic});
            extra = size + 4;
        } else {
            for (const auto& line : caption) {
                line.place(label, 0, extra);
                extra += line.height;
            }
            extra += 4;
        }
        for (auto& item : repeat_header.children) {
            item.anchor.clear();
            item.y += extra;
        }
        repeat_header.height += extra;
        repeat_header.children.insert(repeat_header.children.end(), label.begin(), label.end());
        headers.push_back(std::move(repeat_header));
        if (have_foot) {
            feet.push_back(std::move(foot));
        }
        const size_t foot_index = have_foot ? feet.size() : 0;
        for (size_t i = 0; i < table.size(); ++i) {
            if (i == 1 && data == 2) {
                continue; // continuation head is not drawn on the first page
            }
            if (i > 0) {
                const int need = table[i].height + (i == data ? first_height : headers.back().height) +
                                 (have_foot ? feet.back().height : 0);
                if (need > capacity) {
                    throw FrameFitError("table row group and header exceed column height");
                }
                if (i > data) {
                    table[i].repeat = headers.size();
                }
                if (have_foot) {
                    table[i].foot = foot_index;
                }
            }
            if (have_foot && i == 0) {
                table[i].foot = foot_index;
            }
            append(std::move(table[i]));
        }
    }

    // Pack a caption and its object into one movable unit. Large tables
    // retain their normal continuation headers and legal row breaks.
    void float_group(size_t first, int placement, int capacity) {
        if (!placement || first >= rows.size()) {
            return;
        }
        Box group{};
        group.gap = std::max(3, rows[first].gap);
        // Top floats paint their separation below the object. Include the
        // trailing caption margin when collapsing the group into one box.
        if (placement == 1) {
            group.gap = std::max(group.gap, rows.back().after);
        }
        group.breakBefore = rows[first].breakBefore;
        group.placement = placement;
        group.avoidAfter = rows.back().avoidAfter;
        for (size_t i = first; i < rows.size(); ++i) {
            const auto& part = rows[i];
            if (part.noteHeight || (i != first && part.breakBefore)) {
                return;
            }
            group.height += part.extent(i == first);
            if (group.height + group.gap > capacity) {
                return;
            }
        }
        int y = 0;
        for (size_t i = first; i < rows.size(); ++i) {
            auto& part = rows[i];
            if (i != first) {
                y += part.gap;
            }
            if (part.children.empty()) {
                part.place(group.children, 0, y);
            } else {
                for (auto& child : part.children) {
                    child.y += y;
                    group.children.push_back(std::move(child));
                }
            }
            y += part.height;
        }
        rows.resize(first);
        rows.push_back(std::move(group));
    }

    Box take_single_float() && {
        if (rows.size() != 1 || !rows.front().placement) {
            throw std::logic_error("expected one packed float");
        }
        return std::move(rows.front());
    }

    // When a float just misses the remaining space, fill it with following
    // prose up to a legal break. A queue of top floats may move together
    // across headings if it fits the next column and leaves no orphan heading.
    size_t fit_column(size_t start, int capacity, size_t wideAfter = SIZE_MAX) {
        size_t stop = fit(start, capacity, true);
        // A later top float cannot overtake a spanning float awaiting the next
        // sheet. Let intervening prose fill this column using normal deferral.
        bool bottomQueued = false;
        for (size_t i = start; i < stop; ++i) {
            bottomQueued |= rows[i].placement == 2;
            if (!bottomQueued && i < wideAfter) continue;
            if (rows[i].placement == 1 && !rows[i].avoidAfter &&
                (i == start || !rows[i - 1].avoidAfter)) {
                touchedFloat = true;
                stop = i;
                break;
            }
        }
        // Moving prose ahead of a kept float would sever its trailing keep
        // and attach it to a different row on the next column.
        if ((stop == start && start < wideAfter) || stop == rows.size() || !rows[stop].placement ||
            rows[stop].breakBefore || rows[stop].deferred || rows[stop].avoidAfter) {
            return stop;
        }
        // Deferral scans forward and can rotate the row order. Recompute
        // this boundary and the page beginning at the displaced float.
        touchedFloat = true;
        int left = capacity - rows[start].continuationGap;
        if (rows[start].repeat) {
            left -= headers[rows[start].repeat - 1].height;
        }
        if (rows[start].foot) {
            left -= feet[rows[start].foot - 1].height;
        }
        bool prose = false;
        for (size_t i = start; i < stop; ++i) {
            const auto& r = rows[i];
            left -= r.extent(!prose && r.in_flow()) + r.noteHeight;
            prose |= r.in_flow();
        }
        const bool top = rows[stop].placement == 1;
        int queued = 1;
        int pending = rows[stop].extent(false);
        size_t next = stop;
        for (size_t i = stop + 1; i < rows.size(); ++i) {
            const auto& r = rows[i];
            if (r.breakBefore || r.repeat || r.foot || r.noteHeight) {
                break;
            }
            if (r.placement) {
                // A bottom float following the blocked top float may share
                // its next column if the two fit there together.
                const bool pairedBottom = stop >= wideAfter && r.placement == 2;
                if (!top || (r.placement != 1 && !pairedBottom) || r.deferred || r.avoidAfter ||
                    (topFloatLimit && queued >= topFloatLimit) ||
                    r.extent(false) > capacity - pending) {
                    break;
                }
                ++queued;
                pending += r.extent(false);
                continue;
            }
            // A destination on ordinary prose moves with its line. In
            // particular an anchored run-in heading need not block auto floats.
            const bool anchored = !r.line.anchor.empty() &&
                                  (rows[stop].placement != 3 || r.line.text.empty());
            if (!r.children.empty() || (r.line.headingLevel ? !top : anchored)) {
                break;
            }
            left -= r.extent(!prose);
            prose = true;
            if (left < 0) {
                break;
            }
            if (!r.avoidAfter && !r.line.headingLevel) {
                next = i + 1;
            }
        }
        if (next == stop) {
            return stop;
        }
        auto first = rows.begin() + static_cast<std::ptrdiff_t>(stop);
        auto last = rows.begin() + static_cast<std::ptrdiff_t>(next);
        auto split = std::stable_partition(first, last, [](const Box& row) {
            return !row.placement;
        });
        for (auto it = split; it != last; ++it) {
            it->deferred = true;
        }
        return static_cast<size_t>(split - rows.begin());
    }

    size_t source_byte(size_t row) const {
        return rows.at(row).sourceByte;
    }

    size_t size() const {
        return rows.size();
    }

    // At a fresh column the first caption line loses its leading gap.
    int caption_height(size_t first, int following_gap) const {
        if (first >= rows.size()) {
            return 0;
        }
        int height = std::max(following_gap, rows.back().after);
        for (size_t i = first; i < rows.size(); ++i) {
            height += rows[i].extent(i == first);
        }
        return height;
    }

    bool forced_start(size_t index) const {
        return index < rows.size() && rows[index].breakBefore != 0;
    }

    bool page_start(size_t index) const {
        inspected = std::max(inspected, std::min(rows.size(), index + 1));
        return index < rows.size() && rows[index].breakBefore == 2;
    }

    // Greedily fill one column, backtracking to the latest legal break.
    size_t fit(size_t start, int capacity, bool force) const {
        if (start < rows.size() && rows[start].repeat) {
            capacity -= headers[rows[start].repeat - 1].height;
        }
        size_t foot_reserve = start < rows.size() ? rows[start].foot : 0;
        if (foot_reserve) {
            capacity -= feet[foot_reserve - 1].height;
        }
        if (start < rows.size()) {
            capacity -= rows[start].continuationGap;
        }
        size_t end = start;
        size_t legal = start;
        int topFloats = 0;
        bool prose = false;
        while (end < rows.size()) {
            inspected = std::max(inspected, end + 1);
            auto& r = rows[end];
            if (end != start && r.breakBefore) {
                return end;
            }
            if (topFloatLimit && r.placement == 1 && ++topFloats > topFloatLimit) {
                break;
            }
            if (!foot_reserve && r.foot) {
                foot_reserve = r.foot;
                capacity -= feet[foot_reserve - 1].height;
            }
            capacity -= r.extent(!prose && r.in_flow()) + r.noteHeight;
            prose |= r.in_flow();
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
              int column_width,
              PageFooter* footer = nullptr,
              bool emit = true,
              std::vector<PlacedRow>* placements = nullptr,
              int justifyBottom = 0) const {
        auto paint = [&](const Box& box, size_t row, int top, bool auxiliary = false) {
            if (!emit)
                return;
            box.place(page, x, top);
            if (placements)
                placements->push_back({row, page.size(), top, top + box.height, auxiliary});
        };
        const int leading = first < end ? rows[first].continuationGap : 0;
        int height = leading;
        for (auto i = first; i < end; ++i) {
            const auto& r = rows[i];
            height += r.noteHeight;
            if (r.placement == 1 || (r.placement == 3 && r.deferred)) {
                paint(r, i, y);
                y += r.height + r.gap;
            }
        }
        if (first < end && rows[first].repeat) {
            const auto& header = headers[rows[first].repeat - 1];
            paint(header, first, y, true);
            y += header.height;
        }
        size_t foot_slot = 0;
        for (auto i = first; i < end; ++i) {
            if (rows[i].foot) {
                foot_slot = rows[i].foot;
            }
        }
        ParagraphSpacing spacing;
        const bool stretch = (justifyBottom || justifyColumns) && !alignTop && end < rows.size() &&
                             !rows[end].breakBefore && !(justifyColumns && foot_slot);
        // Use a single budget for column justification and bounded paragraph gaps.
        auto room = [&](const Box& row) {
            if (stretch && justifyColumns && !row.boundedBefore)
                return 2 * row.stretchBefore;
            if (row.paragraphStart)
                return std::max(0, (stretch ? row.gapMax : row.preferredGap) - row.gap);
            return 0;
        };
        if (first < end) {
            int remaining = (justifyBottom ? justifyBottom : bottom) - y - height;
            bool firstBody = true, bounded = false;
            for (auto i = first; i < end; ++i) {
                const auto& r = rows[i];
                if (r.placement == 2)
                    remaining -= r.height + r.gap;
                if (!r.in_flow())
                    continue;
                remaining -= r.extent(firstBody);
                if (!firstBody) {
                    bounded |= r.boundedBefore;
                    spacing.add(room(r));
                }
                firstBody = false;
            }
            if (foot_slot && ((end < rows.size() && rows[end].foot == foot_slot) ||
                              rows[end - 1].foot == foot_slot))
                remaining -= feet[foot_slot - 1].height;
            spacing.distribute(remaining, stretch && justifyColumns && !bounded);
        }
        bool prose = false;
        int shift = 0;
        int floats = 0;
        for (auto i = first; i < end; ++i) {
            const auto& r = rows[i];
            if (r.placement == 2) {
                floats += r.height + r.gap;
            }
            if (!r.in_flow()) {
                continue;
            }
            y += r.extent(!prose);
            if (prose)
                shift = spacing.offset(room(r));
            paint(r, i, y - r.height + shift);
            prose = true;
        }
        y += shift;
        if (foot_slot) {
            const auto& foot = feet[foot_slot - 1];
            const bool continues = end < rows.size() && rows[end].foot == foot_slot;
            const bool ends = first < end && rows[end - 1].foot == foot_slot;
            if (continues || ends) {
                // Keep the foot under the last body row on continuation and final pages.
                paint(foot, end - 1, y, true);
                y += foot.height;
            }
        }
        if (floats) {
            int cursor = bottom - height - floats;
            if (cursor < y) {
                throw std::runtime_error("float overlaps body");
            }
            for (auto i = first; i < end; ++i) {
                if (rows[i].placement == 2) {
                    cursor += rows[i].gap;
                    paint(rows[i], i, cursor);
                    cursor += rows[i].height;
                }
            }
            y = cursor;
        }
        if (!height) {
            return y;
        }
        int top = bottom - height;
        if (top < y) {
            throw std::runtime_error("footnotes overlap column body");
        }
        if (footer) {
            footer->top = std::min(footer->top, top);
        }
        if (!emit)
            return bottom;
        // One hairline per column, inside the reserved leading of its first note.
        int inset = 0;
        auto noteOwner = first;
        for (auto i = first; i < end; ++i) {
            if (rows[i].noteHeight) {
                noteOwner = i;
                inset = rows[i].noteLeft;
                column_width -= inset + rows[i].noteRight;
                break;
            }
        }
        const auto extent = std::to_string(std::min(64, column_width / 3) * 100);
        Line divider{x + inset, top + 3, 1, "", Face::roman};
        divider.runs.push_back({0, .01, "0 0 m " + extent + " 0 l " + extent + " 40 l 0 40 l h f"});
        const auto first_note = page.size();
        page.push_back(std::move(divider));
        if (placements)
            placements->push_back({noteOwner, page.size(), top, top + 4, true});
        top += leading;
        for (auto i = first; i < end; ++i) {
            for (auto line : rows[i].notes) {
                line.x += x;
                line.y += top;
                page.push_back(std::move(line));
            }
            if (placements && !rows[i].notes.empty())
                placements->push_back({i, page.size(), top, top + rows[i].noteHeight, true});
            top += rows[i].noteHeight;
        }
        if (footer) {
            for (auto i = first_note; i < page.size(); ++i) {
                footer->lines.push_back(i);
            }
        }
        return footer ? y : bottom;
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
