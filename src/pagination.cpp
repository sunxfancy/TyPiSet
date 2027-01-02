#include <typiset/error.hpp>
#include "pagination.hpp"

namespace typiset::flow {
static int balanced_height(const flow::VBox& body, size_t at, int capacity, int columns) {
    auto fits = [&](int height) {
        auto pos = at;
        for (int c = 0; c < columns && pos < body.size(); ++c) {
            pos = body.fit(pos, height, false);
            if (body.page_start(pos)) {
                // A forced page break ends this column group. A group that
                // itself starts with a break must still fit at least one row.
                return pos > at;
            }
        }
        return pos == body.size();
    };
    // Minimize the height of the closing columns without relaxing keeps.
    if (!body.sequential_columns && columns > 1 && fits(capacity)) {
        int low = 0;
        while (low < capacity) {
            int mid = (low + capacity) / 2;
            if (fits(mid)) {
                capacity = mid;
            } else {
                low = mid + 1;
            }
        }
    }
    return capacity;
}

void place_front_matter(const std::vector<Box>& rows,
                        const PageGeometry& page,
                        Layout& result,
                        int& top,
                        int& after,
                        flow::PageFooter& footer) {
    for (auto& row : rows) {
        if (row.height + row.note_height > page.available_height) {
            throw Error(ErrorCode::layout, "front matter too tall");
        }
        if (top != page.profile.margin) {
            top += std::max(row.gap, after);
        }
        if (top + row.height + row.note_height > footer.top) {
            result.pages.emplace_back();
            top = page.profile.margin;
            footer = {page.bottom, {}};
        }
        row.place(result.pages.back(), page.left(result.pages.size()), top);
        top += row.height;
        after = row.after;
        if (!row.notes.empty()) {
            const int limit = footer.top;
            const int note_top = limit - row.note_height;
            const auto previous = footer.lines.size();
            const auto first = result.pages.back().size();
            // A stacked single-column footer already has a rule above its first note.
            if (!previous || page.regions.size() > 1) {
                const auto extent = std::to_string(std::min(64, page.content_width / 3) * 100);
                Line divider{page.left(result.pages.size()), note_top + 3, 1, "", Face::roman};
                divider.runs.push_back(
                    {0, .01, "0 0 m " + extent + " 0 l " + extent + " 40 l 0 40 l h f"});
                result.pages.back().push_back(std::move(divider));
            }
            for (auto line : row.notes) {
                line.x += page.left(result.pages.size());
                line.y += note_top;
                result.pages.back().push_back(std::move(line));
            }
            footer.top = note_top;
            for (size_t i = first; i < result.pages.back().size(); ++i) {
                footer.lines.push_back(i);
            }
            footer.stack(result.pages.back(), previous, limit, page.bottom);
        }
    }
}

int paginate(flow::VBox& body,
             const PageGeometry& page,
             Layout& result,
             int top,
             flow::PageFooter& footer,
             flow::PaginationMemo* memo,
             std::deque<WideFloat>& pending) {
    const int count = static_cast<int>(page.regions.size());
    flow::PaginationPass pass(memo, body, count);
    VBox::PageSequence sequence;
    size_t at = 0;
    // A spanning top float is eligible once both columns have passed its
    // source position. Reserve its full height before balancing the next sheet.
    while (at < body.size() || !pending.empty()) {
        while (!pending.empty() && pending.front().after_row <= at) {
            const auto& box = pending.front().box;
            if (top + box.height > footer.top) {
                // Leave the next float queued while prose fills the space
                // below an earlier float. Drain the queue after the last row.
                if (at < body.size() && top > page.profile.margin) {
                    break;
                }
                result.pages.emplace_back();
                top = page.profile.margin;
                footer = {page.bottom, {}};
            }
            box.place(result.pages.back(), page.left(result.pages.size()), top);
            top += box.height + std::max(box.gap, box.after);
            pending.pop_front();
        }
        if (at == body.size()) {
            return top;
        }
        const int limit = footer.top;
        const auto previous_notes = footer.lines.size();
        int capacity = limit - top;
        body.begin_page(at);
        const auto* saved =
            pending.empty() && body.stable_page() ? pass.lookup(at, capacity) : nullptr;
        if (!saved && (top != page.profile.margin || limit != page.bottom) &&
            body.fit(at, capacity, false) == at) {
            result.pages.emplace_back();
            top = page.profile.margin;
            footer = {page.bottom, {}};
            continue;
        }
        int bottom = top;
        const auto start = at;
        flow::PagePlan plan{capacity};
        if (saved) {
            plan = *saved;
        } else {
            capacity = balanced_height(body, at, capacity, count);
            plan.balanced_height = capacity;
        }
        for (int c = 0; c < count && at < body.size(); ++c) {
            const auto& frame = page.regions[c].bounds;
            if (saved && !plan.ends[c]) {
                break;
            }
            const auto end =
                saved ? start + plan.ends[c]
                      : body.fit_column(at,
                                        capacity,
                                        pending.empty() ? SIZE_MAX : pending.front().after_row,
                                        count == 1 && pending.empty() &&
                                                top == page.profile.margin && limit == page.bottom
                                            ? &sequence
                                            : nullptr);
            if (!saved && c > 0 && end == at) {
                break;
            }
            if (end <= at || end > body.size()) {
                throw Error(ErrorCode::layout,
                            "article content does not fit: col " + std::to_string(c) +
                                " capacity " + std::to_string(capacity) + " from " +
                                std::to_string(at) + " to " + std::to_string(end) + " cached " +
                                std::to_string(saved != nullptr));
            }
            plan.ends[c] = end - start;
            bottom = std::max(bottom,
                              body.place(result.pages.back(),
                                         at,
                                         end,
                                         page.left(result.pages.size()) + frame.x,
                                         top,
                                         limit,
                                         frame.width,
                                         &footer,
                                         true,
                                         nullptr,
                                         top + plan.balanced_height,
                                         count > 1 || !previous_notes));
            at = end;
            if (body.page_start(at)) {
                break;
            }
        }
        footer.stack(result.pages.back(), previous_notes, limit, page.bottom);
        if (!saved) {
            plan.inspected = body.read_end() - start;
        }
        pass.save(start, plan, saved != nullptr, body.stable_page());
        if (at == body.size() && pending.empty()) {
            return bottom;
        }
        result.pages.emplace_back();
        top = page.profile.margin;
        footer = {page.bottom, {}};
    }
    return top;
}

} // namespace typiset::flow
