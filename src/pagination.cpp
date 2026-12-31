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
    if (columns > 1 && fits(capacity)) {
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
        if (row.height > page.available_height) {
            throw Error(ErrorCode::layout, "front matter too tall");
        }
        if (top != page.profile.margin) {
            top += std::max(row.gap, after);
        }
        if (top + row.height > page.bottom) {
            result.pages.emplace_back();
            top = page.profile.margin;
        }
        row.place(result.pages.back(), page.left(result.pages.size()), top);
        top += row.height;
        after = row.after;
        if (!row.notes.empty()) {
            int note_top = page.bottom - row.note_height;
            if (note_top < top) {
                throw Error(ErrorCode::layout, "front matter footnotes overlap the byline");
            }
            const auto extent = std::to_string(std::min(64, page.content_width / 3) * 100);
            Line divider{page.left(result.pages.size()), note_top + 3, 1, "", Face::roman};
            divider.runs.push_back(
                {0, .01, "0 0 m " + extent + " 0 l " + extent + " 40 l 0 40 l h f"});
            result.pages.back().push_back(std::move(divider));
            for (auto line : row.notes) {
                line.x += page.left(result.pages.size());
                line.y += note_top;
                result.pages.back().push_back(std::move(line));
            }
            footer.top = std::min(footer.top, note_top);
        }
    }
}

int paginate(flow::VBox& body,
             const PageGeometry& page,
             Layout& result,
             int top,
             flow::PageFooter& footer,
             flow::PaginationMemo* memo) {
    const int count = static_cast<int>(page.regions.size());
    flow::PaginationPass pass(memo, body, count);
    size_t at = 0;
    while (at < body.size()) {
        const int limit = footer.top;
        const auto previous_notes = footer.lines.size();
        int capacity = limit - top;
        body.begin_page(at);
        const auto* saved = body.stable_page() ? pass.lookup(at, capacity) : nullptr;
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
        }
        for (int c = 0; c < count && at < body.size(); ++c) {
            const auto& frame = page.regions[c].bounds;
            if (saved && !plan.ends[c]) {
                break;
            }
            const auto end = saved ? start + plan.ends[c] : body.fit_column(at, capacity);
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
                                         &footer));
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
        if (at == body.size()) {
            return bottom;
        }
        result.pages.emplace_back();
        top = page.profile.margin;
        footer = {page.bottom, {}};
    }
    return top;
}

} // namespace typiset::flow
