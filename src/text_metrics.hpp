#pragma once
#include "boxes.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace typiset::flow {
// Limit continuation indentation so deep nesting leaves room for identifiers.
inline int listing_indent(std::string_view text, int columns) {
    const auto separator = text.find("  ", text.find_first_not_of(' '));
    const int gutter = separator < 10 ? int(separator) + 2 : 4;
    const auto start = text.find_first_not_of(' ', separator < 10 ? gutter : 0);
    const int indent = start == text.npos ? 0 : int(start);
    return std::min({std::max(gutter, indent + 2), gutter + 4, columns / 3});
}

// A specified baseline already reserves space for ordinary descenders.
// Only add external clearance when the formula exceeds the text box.
inline void fit_inline_math(
    int& up, int& down, int size, int leading, const Formula& formula, double scale, bool compact) {
    const int ascent = int(std::ceil(scale * formula.ascent));
    const int descent = int(std::ceil(scale * formula.descent));
    if (compact && leading >= size) {
        // Reserve the upper fifth of the following em for subscripts.
        // Any ascender entering that space adds its excess to the line.
        const int reserve = size / 5;
        up = std::max(up, ascent + reserve);
        down = std::max(down, descent - reserve);
        return;
    }
    up = std::max(up, ascent + (!leading || ascent > size));
    down = std::max(down, descent + (!leading || descent > leading - size));
}

using Fonts = std::vector<FontResource>;
int advance(Face face, char c);
void paint_inline_line(Box& row, const Block& b, size_t source, std::string_view text, int size);

} // namespace typiset::flow
