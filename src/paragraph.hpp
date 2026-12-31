#pragma once
#include "text_metrics.hpp"

namespace typiset::flow {
std::vector<Box>
wrap(const Block& b, int width, int base, const Fonts& fonts, bool bold = false, bool cell = false);

} // namespace typiset::flow
