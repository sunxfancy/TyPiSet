#pragma once
#include "text_metrics.hpp"

namespace typiset::flow {
Box grid_row(const Block& b,
             int width,
             int base,
             bool last,
             const Fonts& fonts,
             std::string_view alignment = {},
             const Appearance* table_style = nullptr);
std::vector<Box> advanced_grid(const std::vector<Block>& blocks,
                               size_t first,
                               size_t end,
                               int width,
                               int base,
                               int capacity,
                               const Fonts& fonts,
                               Target target);

} // namespace typiset::flow
