#pragma once
#include <typiset/error.hpp>
#include "paragraph_spacing.hpp"
#include <algorithm>
#include <span>
#include <stdexcept>
#include <typiset/typiset.hpp>
#include <vector>

namespace typiset::flow {
// A different frame can satisfy these geometry constraints. Invalid document
// errors must still propagate to the caller.
struct FrameFitError : typiset::Error {
    explicit FrameFitError(std::string message)
        : typiset::Error(ErrorCode::layout, std::move(message)) {}
};

// Horizontal units are 1/1000 pt. Vertical metrics and positioned lines use pt.
inline int line_height(const Appearance& style, int size, int natural, size_t row = 0) {
    if (style.paragraph.line_height <= 0) {
        return natural;
    }
    if (style.paragraph.line_height <= Appearance::kFixedLeadingLimit) {
        return std::max(size + 1, style.paragraph.line_height);
    }
    // Round cumulative advances, not each step independently. A 9pt font at
    // 1.2 leading spans exactly 54pt over five intervals, even on an integer grid.
    const int milli = (style.paragraph.line_height - Appearance::kFixedLeadingLimit) * size;
    const int phase = static_cast<int>(row % 1000);
    const int step = ((phase + 1) * milli + 500) / 1000 - (phase * milli + 500) / 1000;
    return std::max(size + 1, step);
}

inline int
continuation_indent(const Appearance& style, bool reference, int base, int width, int size) {
    const int requested = style.paragraph.hanging_indent < 0 ? (reference ? base : 0)
                                                             : style.paragraph.hanging_indent;
    return std::min(requested, std::max(0, width - 2 * size));
}

inline bool justify_text(const Block& b, bool centered, bool reference) {
    return b.appearance.paragraph.alignment == TextAlign::justify ||
           (b.appearance.paragraph.alignment == TextAlign::automatic && !centered && !reference &&
            !b.level);
}

inline int padding_or_zero(int value) {
    return value < 0 ? 0 : value;
}

inline int left_inset(const Appearance& style, int width, int extra = 0) {
    const int inset =
        extra + style.inset + padding_or_zero(style.padding.left) + style.border.width;
    return std::min(std::max(0, width - 2), std::max(0, inset));
}

inline int right_inset(const Appearance& style, int width) {
    const int inset = style.inset_right + padding_or_zero(style.padding.right) + style.border.width;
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
    bool avoid_after;
    int rise = 0;
    std::vector<Line> children;
    size_t repeat = 0; // One-based continuation header index.
    size_t foot = 0;   // One-based table foot index.

    // Column-bottom material travels with the first line citing it.
    int placement = 0;
    bool deferred = false;
    // Continuation rows consume only footnote space. At a new column
    // reserve leading for the separator independently of paragraph spacing.
    int continuation_gap = 0;
    int note_height = 0;
    std::vector<Line> notes;
    int break_before = 0; // 1 starts a column, 2 starts a page.
    int after = 0;        // Fold into the next gap, never into the final line's height.

    bool keep_next_in_group = false;
    int note_left = 0, note_right = 0;
    int stretch_before = 0;
    size_t source_byte = 0; // Paragraph line start before shaping or hyphenation.

    bool paragraph_start = false, bounded_before = false, bounded_after = false;
    int gap_max = 0, preferred_gap = 0;
    int after_min = -1, after_max = -1;

    bool in_flow() const {
        return !(note_height && !height) && (placement == 0 || (placement == 3 && !deferred));
    }

    int extent(bool first) const {
        return height + (first ? 0 : gap);
    }

    void place(std::vector<Line>& page, int x, int top) const {
        auto emit = [&](Line item) {
            if (item.paragraph_row) {
                item.column_origin = x;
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
        available -= row.extent(!prose && row.in_flow()) + row.note_height;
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
        if (cut < static_cast<size_t>(style.breaks.orphans) ||
            rows.size() - cut < static_cast<size_t>(style.breaks.widows)) {
            rows[cut - 1].avoid_after = true;
        }
    }
}

struct RowMetrics {
    int height, gap, note_height, continuation_gap, break_before, header_height, placement;
    bool avoid_after;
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
    std::vector<Box> rows_;
    std::vector<Box> headers_;
    std::vector<Box> feet_;
    int pending_break_ = 0;
    mutable size_t inspected_ = 0;
    mutable bool touched_float_ = false;

  public:
    // Zero leaves the top float count constrained only by available space.
    int top_float_limit = 0;
    bool justify_columns = false;
    bool align_top = false;
    bool sequential_columns = false;

    std::vector<RowMetrics> metrics() const {
        std::vector<RowMetrics> result;
        result.reserve(rows_.size());
        for (const auto& r : rows_) {
            result.push_back({r.height,
                              r.gap,
                              r.note_height,
                              r.continuation_gap,
                              r.break_before,
                              (r.repeat ? headers_[r.repeat - 1].height : 0) +
                                  (r.foot ? feet_[r.foot - 1].height : 0),
                              r.placement,
                              r.avoid_after});
        }
        return result;
    }

    void begin_page(size_t at) {
        inspected_ = at;
        touched_float_ = at < rows_.size() && rows_[at].deferred;
    }

    size_t read_end() const {
        return inspected_;
    }

    bool stable_page() const {
        return !touched_float_;
    }

    void request_break(int kind) {
        pending_break_ = std::max(pending_break_, kind);
    }

    void group_breaks(size_t first, bool inside, bool after, bool avoid_after) {
        if (first >= rows_.size()) {
            return;
        }
        if (inside) {
            for (size_t i = first; i + 1 < rows_.size(); ++i) {
                rows_[i].keep_next_in_group = true;
            }
        }
        rows_.back().keep_next_in_group = after;
        rows_.back().avoid_after |= avoid_after;
    }

    // Resolve environment keeps after packing, before pagination memoization.
    // Forced boundaries split the group. Leave local heading and paragraph
    // constraints intact if the group cannot fit even in a fresh column.
    void resolve_groups(int capacity) {
        for (size_t first = 0; first < rows_.size();) {
            size_t end = first + 1;
            while (end < rows_.size() && rows_[end - 1].keep_next_in_group &&
                   !rows_[end].break_before) {
                ++end;
            }
            if (end > first + 1) {
                int left = capacity - rows_[first].continuation_gap;
                if (rows_[first].repeat) {
                    left -= headers_[rows_[first].repeat - 1].height;
                }
                if (rows_[first].foot) {
                    left -= feet_[rows_[first].foot - 1].height;
                }
                if (fits_fresh_column(std::span(rows_).subspan(first, end - first), left)) {
                    for (auto i = first; i + 1 < end; ++i) {
                        rows_[i].avoid_after = true;
                    }
                }
            }
            first = end;
        }
    }

    void append(Box box) {
        box.break_before = std::max(box.break_before, std::exchange(pending_break_, 0));
        if (!rows_.empty()) {
            const auto& prev = rows_.back();
            // Collapse each bound independently, fitting at the lower bound.
            if (box.paragraph_start || prev.bounded_after) {
                box.bounded_before |= prev.bounded_after;
                if (!box.paragraph_start) {
                    box.paragraph_start = true;
                    box.preferred_gap = box.gap_max = box.gap;
                }
                box.gap = std::max(box.gap, prev.after_min < 0 ? prev.after : prev.after_min);
                box.preferred_gap = std::max(box.preferred_gap, prev.after);
                box.gap_max =
                    std::max(box.gap_max, prev.after_max < 0 ? 2 * prev.after : prev.after_max);
            } else {
                box.gap = std::max(box.gap, prev.after);
            }
        }
        rows_.push_back(std::move(box));
    }

    // Translate once during measurement, including material that is drawn
    // independently of its source row during continuation.
    void inset(int dx, int right) {
        auto shift = [dx, right](Box& row) {
            row.note_left = dx;
            row.note_right = right;
            row.line.x += dx;
            for (auto& line : row.children) {
                line.x += dx;
            }
            for (auto& line : row.notes) {
                line.x += dx;
            }
        };
        for (auto& row : rows_) {
            shift(row);
        }
        for (auto& row : headers_) {
            shift(row);
        }
        for (auto& row : feet_) {
            shift(row);
        }
    }

    // Assemble a frame-local window. Keep one overflow row for fit() to
    // backtrack over keeps. Header and footer indices belong to the source.
    void append_window(const VBox& source, size_t first, int& remaining, int boundary) {
        const auto header_base = headers_.size(), foot_base = feet_.size();
        headers_.insert(headers_.end(), source.headers_.begin(), source.headers_.end());
        feet_.insert(feet_.end(), source.feet_.begin(), source.feet_.end());
        request_break(boundary);
        for (auto i = first; i < source.rows_.size() && remaining >= 0; ++i) {
            auto row = source.rows_[i];
            if (row.repeat) {
                row.repeat += header_base;
            }
            if (row.foot) {
                row.foot += foot_base;
            }
            // A lower bound suffices. The fitter includes gaps and repeated material.
            remaining -= row.height + row.note_height;
            append(std::move(row));
            if (rows_.size() > 1 && rows_.back().break_before) {
                break;
            }
        }
    }

    void append_table(std::vector<Box> table,
                      int size,
                      int capacity,
                      const std::vector<Box>& caption = {}) {
        if (table.size() < 2) {
            throw Error(ErrorCode::layout, "table needs a data row");
        }
        Box header = table.front();
        size_t data = 1;
        Box repeat_header = header;
        if (table.size() > 2 && table[1].continuation_gap == -1) {
            repeat_header = table[1];
            repeat_header.continuation_gap = 0;
            data = 2;
        }
        Box foot{};
        bool have_foot = false;
        if (!table.empty() && table.back().continuation_gap == -2) {
            foot = table.back();
            foot.continuation_gap = 0;
            table.pop_back();
            have_foot = true;
        }
        if (table.size() >= 3 && table.back().continuation_gap == -3) {
            table.back().continuation_gap = 0;
            table[table.size() - 2].keep_next_in_group = true;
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
        headers_.push_back(std::move(repeat_header));
        if (have_foot) {
            feet_.push_back(std::move(foot));
        }
        const size_t foot_index = have_foot ? feet_.size() : 0;
        for (size_t i = 0; i < table.size(); ++i) {
            if (i == 1 && data == 2) {
                continue; // continuation head is not drawn on the first page
            }
            if (i > 0) {
                const int need = table[i].height +
                                 (i == data ? first_height : headers_.back().height) +
                                 (have_foot ? feet_.back().height : 0);
                if (need > capacity) {
                    throw FrameFitError("table row group and header exceed column height");
                }
                if (i > data) {
                    table[i].repeat = headers_.size();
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
        if (!placement || first >= rows_.size()) {
            return;
        }
        Box group{};
        group.gap = std::max(3, rows_[first].gap);
        // Top floats paint their separation below the object. Include the
        // trailing caption margin when collapsing the group into one box.
        if (placement == 1) {
            group.gap = std::max(group.gap, rows_.back().after);
        }
        group.break_before = rows_[first].break_before;
        group.placement = placement;
        group.avoid_after = rows_.back().avoid_after;
        for (size_t i = first; i < rows_.size(); ++i) {
            const auto& part = rows_[i];
            if (part.note_height || (i != first && part.break_before)) {
                return;
            }
            group.height += part.extent(i == first);
            if (group.height + group.gap > capacity) {
                return;
            }
        }
        int y = 0;
        for (size_t i = first; i < rows_.size(); ++i) {
            auto& part = rows_[i];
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
        rows_.resize(first);
        rows_.push_back(std::move(group));
    }

    Box take_single_float() && {
        if (rows_.size() != 1 || !rows_.front().placement) {
            throw std::logic_error("expected one packed float");
        }
        return std::move(rows_.front());
    }

    struct PageSequence {
        size_t start = 0, end = 0;
        int capacity = 0;
        std::vector<size_t> cuts;
    };

    // Solve the entire uniform run back to front. Each suffix chooses the
    // fewest pages, then minimizes squared unused space at legal cuts.
    size_t plan_pages(size_t start, int capacity, PageSequence& seq) const {
        if (start >= size() || capacity <= 0)
            return fit(start, capacity, true);
        if (start < seq.start || start >= seq.end || seq.capacity != capacity) {
            seq = {start, start, capacity, {}};
            bool simple = true;
            while (seq.end < size() && (seq.end == start || !forced_start(seq.end))) {
                const auto& r = rows_[seq.end++];
                if (r.placement || r.repeat || r.foot || r.note_height || r.continuation_gap ||
                    r.height <= 0 || r.gap < 0) {
                    simple = false;
                    break;
                }
            }
            const size_t n = seq.end - start;
            if (simple) {
                struct Score {
                    size_t pages = SIZE_MAX;
                    double cost = 0;
                };

                std::vector<Score> best(n + 1);
                best[n] = {0, 0};
                seq.cuts.resize(n);
                for (size_t i = n; i-- > 0;) {
                    int free = capacity;
                    for (size_t j = i; j < n; ++j) {
                        const auto& r = rows_[start + j];
                        free -= r.extent(i == j);
                        if (free < 0)
                            break;
                        if ((j + 1 < n && r.avoid_after) || best[j + 1].pages == SIZE_MAX)
                            continue;
                        const double gap =
                            j + 1 == n ? 2. * std::max(0, free - (capacity - capacity / 4)) : free;
                        const Score candidate{best[j + 1].pages + 1, best[j + 1].cost + gap * gap};
                        if (candidate.pages < best[i].pages ||
                            (candidate.pages == best[i].pages && candidate.cost <= best[i].cost)) {
                            best[i] = candidate;
                            seq.cuts[i] = start + j + 1;
                        }
                    }
                }
            }
        }
        inspected_ = std::max(inspected_, std::min(size(), seq.end + 1));
        if (!seq.cuts.empty() && seq.cuts[start - seq.start])
            return seq.cuts[start - seq.start];
        return fit(start, capacity, true);
    }

    // When a float just misses the remaining space, fill it with following
    // prose up to a legal break. A queue of top floats may move together
    // across headings if it fits the next column and leaves no orphan heading.
    size_t fit_column(size_t start,
                      int capacity,
                      size_t wide_after = SIZE_MAX,
                      PageSequence* plan = nullptr) {
        size_t stop = plan ? plan_pages(start, capacity, *plan) : fit(start, capacity, true);
        // A later top float cannot overtake a spanning float awaiting the next
        // sheet. Let intervening prose fill this column using normal deferral.
        bool bottom_queued = false;
        for (size_t i = start; i < stop; ++i) {
            bottom_queued |= rows_[i].placement == 2;
            if (!bottom_queued && i < wide_after) {
                continue;
            }
            if (rows_[i].placement == 1 && !rows_[i].avoid_after &&
                (i == start || !rows_[i - 1].avoid_after)) {
                touched_float_ = true;
                stop = i;
                break;
            }
        }
        // Moving prose ahead of a kept float would sever its trailing keep
        // and attach it to a different row on the next column.
        if ((stop == start && start < wide_after) || stop == rows_.size() ||
            !rows_[stop].placement || rows_[stop].break_before || rows_[stop].deferred ||
            rows_[stop].avoid_after) {
            return stop;
        }
        // Deferral scans forward and can rotate the row order. Recompute
        // this boundary and the page beginning at the displaced float.
        touched_float_ = true;
        int left = capacity - rows_[start].continuation_gap;
        if (rows_[start].repeat) {
            left -= headers_[rows_[start].repeat - 1].height;
        }
        if (rows_[start].foot) {
            left -= feet_[rows_[start].foot - 1].height;
        }
        bool prose = false;
        for (size_t i = start; i < stop; ++i) {
            const auto& r = rows_[i];
            left -= r.extent(!prose && r.in_flow()) + r.note_height;
            prose |= r.in_flow();
        }
        const bool top = rows_[stop].placement == 1;
        int queued = 1;
        int pending = rows_[stop].extent(false);
        size_t next = stop;
        for (size_t i = stop + 1; i < rows_.size(); ++i) {
            const auto& r = rows_[i];
            if (r.break_before || r.repeat || r.foot || r.note_height) {
                break;
            }
            if (r.placement) {
                // A bottom float following the blocked top float may share
                // its next column if the two fit there together.
                const bool paired_bottom = stop >= wide_after && r.placement == 2;
                if (!top || (r.placement != 1 && !paired_bottom) || r.deferred || r.avoid_after ||
                    (top_float_limit && queued >= top_float_limit) ||
                    r.extent(false) > capacity - pending) {
                    break;
                }
                ++queued;
                pending += r.extent(false);
                continue;
            }
            // A destination on ordinary prose moves with its line. In
            // particular an anchored run-in heading need not block auto floats.
            const bool anchored =
                !r.line.anchor.empty() && (rows_[stop].placement != 3 || r.line.text.empty());
            if (!r.children.empty() || (r.line.heading_level ? !top : anchored)) {
                break;
            }
            left -= r.extent(!prose);
            prose = true;
            if (left < 0) {
                break;
            }
            if (!r.avoid_after && !r.line.heading_level) {
                next = i + 1;
            }
        }
        if (next == stop) {
            return stop;
        }
        auto first = rows_.begin() + static_cast<std::ptrdiff_t>(stop);
        auto last = rows_.begin() + static_cast<std::ptrdiff_t>(next);
        auto split =
            std::stable_partition(first, last, [](const Box& row) { return !row.placement; });
        for (auto it = split; it != last; ++it) {
            it->deferred = true;
        }
        return static_cast<size_t>(split - rows_.begin());
    }

    size_t source_byte(size_t row) const {
        return rows_.at(row).source_byte;
    }

    size_t size() const {
        return rows_.size();
    }

    // At a fresh column the first caption line loses its leading gap.
    int caption_height(size_t first, int following_gap) const {
        if (first >= rows_.size()) {
            return 0;
        }
        int height = std::max(following_gap, rows_.back().after);
        for (size_t i = first; i < rows_.size(); ++i) {
            height += rows_[i].extent(i == first);
        }
        return height;
    }

    bool forced_start(size_t index) const {
        return index < rows_.size() && rows_[index].break_before != 0;
    }

    bool page_start(size_t index) const {
        inspected_ = std::max(inspected_, std::min(rows_.size(), index + 1));
        return index < rows_.size() && rows_[index].break_before == 2;
    }

    // Greedily fill one column, backtracking to the latest legal break.
    size_t fit(size_t start, int capacity, bool force) const {
        if (start < rows_.size() && rows_[start].repeat) {
            capacity -= headers_[rows_[start].repeat - 1].height;
        }
        size_t foot_reserve = start < rows_.size() ? rows_[start].foot : 0;
        if (foot_reserve) {
            capacity -= feet_[foot_reserve - 1].height;
        }
        if (start < rows_.size()) {
            capacity -= rows_[start].continuation_gap;
        }
        size_t end = start;
        size_t legal = start;
        int top_floats = 0;
        bool prose = false;
        while (end < rows_.size()) {
            inspected_ = std::max(inspected_, end + 1);
            auto& r = rows_[end];
            if (end != start && r.break_before) {
                return end;
            }
            if (top_float_limit && r.placement == 1 && ++top_floats > top_float_limit) {
                break;
            }
            if (!foot_reserve && r.foot) {
                foot_reserve = r.foot;
                capacity -= feet_[foot_reserve - 1].height;
            }
            capacity -= r.extent(!prose && r.in_flow()) + r.note_height;
            prose |= r.in_flow();
            if (capacity < 0) {
                break;
            }
            if (!r.avoid_after) {
                legal = end + 1;
            }
            ++end;
        }
        if (end == rows_.size()) {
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
              int justify_bottom = 0,
              bool draw_note_rule = true) const {
        auto paint = [&](const Box& box, size_t row, int top, bool auxiliary = false) {
            if (!emit) {
                return;
            }
            box.place(page, x, top);
            if (placements) {
                placements->push_back({row, page.size(), top, top + box.height, auxiliary});
            }
        };
        const int leading = first < end ? rows_[first].continuation_gap : 0;
        int height = leading;
        for (auto i = first; i < end; ++i) {
            const auto& r = rows_[i];
            height += r.note_height;
            if (r.placement == 1 || (r.placement == 3 && r.deferred)) {
                paint(r, i, y);
                y += r.height + r.gap;
            }
        }
        if (first < end && rows_[first].repeat) {
            const auto& header = headers_[rows_[first].repeat - 1];
            paint(header, first, y, true);
            y += header.height;
        }
        size_t foot_slot = 0;
        for (auto i = first; i < end; ++i) {
            if (rows_[i].foot) {
                foot_slot = rows_[i].foot;
            }
        }
        ParagraphSpacing spacing;
        const bool stretch = (justify_bottom || justify_columns) && !align_top &&
                             end < rows_.size() && !rows_[end].break_before &&
                             !(justify_columns && foot_slot);
        // Use a single budget for column justification and bounded paragraph gaps.
        auto room = [&](const Box& row) {
            if (stretch && justify_columns && !row.bounded_before) {
                return 2 * row.stretch_before;
            }
            if (row.paragraph_start) {
                return std::max(0, (stretch ? row.gap_max : row.preferred_gap) - row.gap);
            }
            return 0;
        };
        if (first < end) {
            int remaining = (justify_bottom ? justify_bottom : bottom) - y - height;
            bool first_body = true, bounded = false;
            for (auto i = first; i < end; ++i) {
                const auto& r = rows_[i];
                if (r.placement == 2) {
                    remaining -= r.height + r.gap;
                }
                if (!r.in_flow()) {
                    continue;
                }
                remaining -= r.extent(first_body);
                if (!first_body) {
                    bounded |= r.bounded_before;
                    spacing.add(room(r));
                }
                first_body = false;
            }
            if (foot_slot && ((end < rows_.size() && rows_[end].foot == foot_slot) ||
                              rows_[end - 1].foot == foot_slot)) {
                remaining -= feet_[foot_slot - 1].height;
            }
            spacing.distribute(remaining, stretch && justify_columns && !bounded);
        }
        bool prose = false;
        int shift = 0;
        int floats = 0;
        for (auto i = first; i < end; ++i) {
            const auto& r = rows_[i];
            if (r.placement == 2) {
                floats += r.height + r.gap;
            }
            if (!r.in_flow()) {
                continue;
            }
            y += r.extent(!prose);
            if (prose) {
                shift = spacing.offset(room(r));
            }
            paint(r, i, y - r.height + shift);
            prose = true;
        }
        y += shift;
        if (foot_slot) {
            const auto& foot = feet_[foot_slot - 1];
            const bool continues = end < rows_.size() && rows_[end].foot == foot_slot;
            const bool ends = first < end && rows_[end - 1].foot == foot_slot;
            if (continues || ends) {
                // Keep the foot under the last body row on continuation and final pages.
                paint(foot, end - 1, y, true);
                y += foot.height;
            }
        }
        if (floats) {
            // Bottom floats belong to the balanced column, while notes stay
            // at the physical page bottom. Use the same budget as spacing.
            const int float_bottom = justify_bottom ? std::min(bottom, justify_bottom) : bottom;
            int cursor = float_bottom - height - floats;
            if (cursor < y) {
                throw Error(ErrorCode::layout, "float overlaps body");
            }
            for (auto i = first; i < end; ++i) {
                if (rows_[i].placement == 2) {
                    cursor += rows_[i].gap;
                    paint(rows_[i], i, cursor);
                    cursor += rows_[i].height;
                }
            }
            y = cursor;
        }
        if (!height) {
            return y;
        }
        int top = bottom - height;
        if (top < y) {
            throw Error(ErrorCode::layout, "footnotes overlap column body");
        }
        if (footer) {
            footer->top = std::min(footer->top, top);
        }
        if (!emit) {
            return bottom;
        }
        // One hairline per column, inside the reserved leading of its first note.
        int inset = 0;
        auto note_owner = first;
        for (auto i = first; i < end; ++i) {
            if (rows_[i].note_height) {
                note_owner = i;
                inset = rows_[i].note_left;
                column_width -= inset + rows_[i].note_right;
                break;
            }
        }
        const auto first_note = page.size();
        if (draw_note_rule) {
            const auto extent = std::to_string(std::min(64, column_width / 3) * 100);
            Line divider{x + inset, top + 3, 1, "", Face::roman};
            divider.runs.push_back(
                {0, .01, "0 0 m " + extent + " 0 l " + extent + " 40 l 0 40 l h f"});
            page.push_back(std::move(divider));
            if (placements) {
                placements->push_back({note_owner, page.size(), top, top + 4, true});
            }
        }
        top += leading;
        for (auto i = first; i < end; ++i) {
            for (auto line : rows_[i].notes) {
                line.x += x;
                line.y += top;
                page.push_back(std::move(line));
            }
            if (placements && !rows_[i].notes.empty()) {
                placements->push_back({i, page.size(), top, top + rows_[i].note_height, true});
            }
            top += rows_[i].note_height;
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
    // Optimize the complete sequence of top-level relation and binary
    // operator breaks. Bound quadratic work for adversarial formulae.
    if (boundaries.size() <= 512 && available > 0 && size > 0 &&
        1LL * f.width * size > 1000LL * available) {
        struct Plan {
            int lines = 1000000;
            double cost = 0;
            size_t next = 0;
        };

        const auto n = boundaries.size();
        std::vector<Plan> plans(n + 1);
        plans[n].lines = 0;
        for (size_t i = n; i-- > 0;) {
            const int left = i ? boundaries[i - 1].x : 0;
            for (size_t j = i; j < n; ++j) {
                const double used = double(boundaries[j].x - left) * size / (1000. * available);
                if (used > 1 && i != j) {
                    break;
                }
                const double gap = std::max(0., 1 - used);
                const auto& rest = plans[j + 1];
                const double cost = rest.cost + 100 * gap * gap + boundaries[j].penalty;
                auto& best = plans[i];
                if (1 + rest.lines < best.lines ||
                    (1 + rest.lines == best.lines && cost <= best.cost)) {
                    best = {1 + rest.lines, cost, j + 1};
                }
            }
        }
        for (size_t i = 0; i < n; i = plans[i].next) {
            result.push_back(boundaries[plans[i].next - 1]);
        }
        return result;
    }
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
            // Avoid a tiny final fragment when a preceding legal operator
            // can move to the same last line without shrinking either row.
            const auto remaining = 1LL * (f.width - end.x) * size;
            if (remaining > 0 && remaining * 4 < h.limit) {
                cost += int((h.limit - 4 * remaining) / (size * 100));
            }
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
