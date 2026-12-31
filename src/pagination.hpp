#pragma once
#include <typiset/error.hpp>
#include "pagination_memo.hpp"
#include <deque>
#include <typiset/flow.hpp>

namespace typiset::flow {
struct PageGeometry {
    Profile profile;
    int content_width;
    int column_gap;
    std::vector<flow::Region> regions;
    int column_width;
    int bottom;
    int available_height;

    PageGeometry(Profile p, flow::Rect measure)
        : profile(p), content_width(measure.width), column_gap(0), regions{{measure, {}}},
          column_width(measure.width), bottom(measure.height), available_height(measure.height) {}

    PageGeometry(Profile p, int gap)
        : profile(p), content_width(p.target.width - p.left_margin() - p.right_margin() - p.gutter),
          column_gap(gap),
          regions(flow::columns({{0, 0, content_width, p.target.height}, {}}, p.columns, gap)),
          column_width(regions.front().bounds.width),
          bottom(p.target.height - std::max(p.bottom_margin(), p.size * 2)),
          available_height(bottom - p.margin) {
        if (column_width < 1) {
            throw Error(ErrorCode::layout, "column gap exceeds page width");
        }
        if (available_height < p.size * 3) {
            throw Error(ErrorCode::layout, "article page too short");
        }
    }

    int left(size_t page_number) const {
        return profile.left_margin() + (page_number % 2 ? profile.gutter : 0);
    }
};

void place_front_matter(const std::vector<Box>& rows,
                        const PageGeometry& page,
                        Layout& result,
                        int& top,
                        int& after,
                        flow::PageFooter& footer);

struct WideFloat {
    size_t after_row;
    Box box;
};

int paginate(flow::VBox& body,
             const PageGeometry& page,
             Layout& result,
             int top,
             flow::PageFooter& footer,
             flow::PaginationMemo* memo,
             std::deque<WideFloat>& pending);
} // namespace typiset::flow
