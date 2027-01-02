#pragma once
#include "text_metrics.hpp"
#include "shaping.hpp"

namespace typiset::flow {
namespace cjk {
// Source indices are UTF-8 byte offsets, including across font changes.
struct Unit {
    unsigned cp;
    size_t byte;
    int font; // negative indices refer to inline formulae, starting at -1
    int advance;
    Face face;
    unsigned level = 0;
    std::vector<ShapedGlyph> glyphs;
};

bool ideograph(unsigned c);
bool discretionary(unsigned cp);
bool prohibited(unsigned a, unsigned b);
bool boundary(unsigned a, unsigned b);
bool mixed(unsigned a, unsigned b);
double hang_amount(unsigned cp, double width, int protrude, bool left);
const FontGlyph* lookup_glyph(const FontResource& font, unsigned cp);
std::vector<Unit> shape(const Block& b, Face face, const Fonts& fonts, bool& rtl);
} // namespace cjk
struct ActiveFlow;
std::vector<Box> unicode_wrap(const Block& b,
                              int width,
                              int base,
                              int size,
                              Face face,
                              bool centered,
                              bool ref,
                              const std::vector<FontResource>& fonts,
                              bool single_line = false,
                              ActiveFlow* active_flow = nullptr);

} // namespace typiset::flow
