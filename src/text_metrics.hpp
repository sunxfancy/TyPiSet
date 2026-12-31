#pragma once
#include "boxes.hpp"

namespace typiset::flow {
using Fonts = std::vector<FontResource>;
int advance(Face face, char c);
void paint_inline_line(Box& row, const Block& b, size_t source, std::string_view text, int size);

} // namespace typiset::flow
