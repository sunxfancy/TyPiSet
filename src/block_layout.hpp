#pragma once
#include "text_metrics.hpp"

namespace typiset::flow {
void add_return_link(Block& block);
bool ink_line(const Line& line);
void decorate_box(Box& row, const Appearance& style, int width, int extra = 0);
void apply_block_spacing(std::vector<Box>& rows, const Appearance& style);
void shift_box(Box& row, int left);
std::vector<Box>
block_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts);
void aligned_boxes(flow::VBox& body,
                   const std::vector<Block>& blocks,
                   size_t begin,
                   size_t end,
                   int width,
                   int base);
const Block& resolve_style(const Block& source, Target target, Block& scratch);
std::vector<Box> panel_rows(const Document& doc,
                            size_t start,
                            int width,
                            int base,
                            int capacity,
                            Target target,
                            const Block& first,
                            int caption_height);
void align_framed_listing_lines(Layout& layout);
} // namespace typiset::flow
