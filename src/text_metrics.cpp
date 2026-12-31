#include "text_metrics.hpp"

namespace typiset::flow {
// PDF base fonts, ASCII advance widths in thousandths of an em.
// Rows correspond to Times Roman, Bold, Italic and Bold Italic in WinAnsi encoding.
constexpr int kWidths[4][95] = {
    {250, 333, 408, 500, 500, 833, 778, 180, 333, 333, 500, 564, 250, 333, 250, 278, 500, 500, 500,
     500, 500, 500, 500, 500, 500, 500, 278, 278, 564, 564, 564, 444, 921, 722, 667, 667, 722, 611,
     556, 722, 722, 333, 389, 722, 611, 889, 722, 722, 556, 722, 667, 556, 611, 722, 722, 944, 722,
     722, 611, 333, 278, 333, 469, 500, 333, 444, 500, 444, 500, 444, 333, 500, 500, 278, 278, 500,
     278, 778, 500, 500, 500, 500, 333, 389, 278, 500, 500, 722, 500, 500, 444, 480, 200, 480, 541},
    {250, 333, 555, 500, 500, 1000, 833, 278,  333, 333, 500, 570, 250, 333, 250, 278,
     500, 500, 500, 500, 500, 500,  500, 500,  500, 500, 333, 333, 570, 570, 570, 500,
     930, 722, 667, 722, 722, 667,  611, 778,  778, 389, 500, 778, 667, 944, 722, 778,
     611, 778, 722, 556, 667, 722,  722, 1000, 722, 722, 667, 333, 278, 333, 581, 500,
     333, 500, 556, 444, 556, 444,  333, 500,  556, 278, 333, 556, 278, 833, 556, 500,
     556, 556, 444, 389, 333, 556,  500, 722,  500, 500, 444, 394, 220, 394, 520},
    {250, 333, 420, 500, 500, 833, 778, 214, 333, 333, 500, 675, 250, 333, 250, 278, 500, 500, 500,
     500, 500, 500, 500, 500, 500, 500, 333, 333, 675, 675, 675, 500, 920, 611, 611, 667, 722, 611,
     611, 722, 722, 333, 444, 667, 556, 833, 667, 722, 611, 722, 611, 500, 556, 722, 611, 833, 611,
     556, 556, 389, 278, 389, 422, 500, 333, 500, 500, 444, 500, 444, 278, 500, 500, 278, 278, 444,
     278, 722, 500, 500, 500, 500, 389, 389, 278, 500, 444, 667, 444, 444, 389, 400, 275, 400, 541},
    {250, 389, 555, 500, 500, 833, 778, 278, 333, 333, 500, 570, 250, 333, 250, 278,
     500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 333, 333, 570, 570, 570, 500,
     832, 667, 667, 667, 722, 667, 667, 722, 778, 389, 500, 667, 611, 889, 722, 722,
     611, 722, 667, 556, 611, 722, 667, 889, 667, 611, 611, 333, 278, 333, 570, 500,
     333, 500, 500, 444, 500, 444, 333, 500, 556, 278, 278, 500, 278, 778, 556, 500,
     500, 500, 389, 389, 278, 556, 444, 667, 500, 444, 389, 348, 220, 348, 570}};

// Helvetica WinAnsi advances, thousandths of an em.
constexpr int kSansWidths[95] = {
    278, 278, 355, 556, 556, 889, 667, 191, 333, 333, 389, 584, 278, 333,  278, 278, 556, 556, 556,
    556, 556, 556, 556, 556, 556, 556, 278, 278, 584, 584, 584, 556, 1015, 667, 667, 722, 722, 667,
    611, 778, 722, 278, 500, 667, 556, 833, 722, 778, 667, 778, 722, 667,  611, 722, 667, 944, 667,
    667, 611, 278, 278, 278, 469, 556, 333, 556, 556, 500, 556, 556, 278,  556, 556, 222, 222, 500,
    222, 833, 556, 556, 556, 556, 333, 500, 278, 556, 500, 722, 500, 500,  500, 334, 260, 334, 584};

int advance(Face face, char c) {
    if (face == Face::mono) {
        return 600;
    }
    if (face == Face::sans) {
        return kSansWidths[c - 32];
    }
    return kWidths[static_cast<int>(face) - 1][c - 32];
}

static int span_color_at(const Appearance& style, size_t pos) {
    for (const auto& span : style.spans) {
        if (pos >= size_t(span.start) && pos < size_t(span.end) && span.color >= 0) {
            return span.color;
        }
    }
    return style.color;
}

static int span_decoration_at(const Appearance& style, size_t pos) {
    for (const auto& span : style.spans) {
        if (pos >= size_t(span.start) && pos < size_t(span.end) && span.decoration) {
            return span.decoration;
        }
    }
    return style.decoration;
}

static bool inline_paint(const Appearance& style) {
    return std::ranges::any_of(style.spans,
                               [](const Span& span) { return span.color >= 0 || span.decoration; });
}

void paint_inline_line(Box& row, const Block& b, size_t source, std::string_view text, int size) {
    if (!inline_paint(b.appearance) || text.empty()) {
        return;
    }
    std::vector<Line> parts;
    size_t i = 0;
    double x = 0;
    while (i < text.size()) {
        const int color = span_color_at(b.appearance, source + i);
        const int deco = span_decoration_at(b.appearance, source + i);
        size_t j = i + 1;
        while (j < text.size() && span_color_at(b.appearance, source + j) == color &&
               span_decoration_at(b.appearance, source + j) == deco) {
            ++j;
        }
        Line part = row.line;
        part.x = row.line.x + int(x);
        part.text = std::string(text.substr(i, j - i));
        part.runs.clear();
        part.color = color;
        double width = 0;
        for (size_t k = 0; k < part.text.size(); ++k) {
            width += advance(part.face, part.text[k]) * size / 1000.;
            if (k) {
                width += b.appearance.font.letter_spacing / 1000.;
            }
            if (part.text[k] == ' ') {
                width += b.appearance.font.word_spacing / 1000.;
            }
        }
        if (deco == 1) {
            const auto x2 = std::to_string(std::max(1, int(width * 100)));
            part.runs.push_back({0, 0, part.text, int(part.face)});
            part.runs.push_back({0, .01, "0 -80 m " + x2 + " -80 l " + x2 + " -40 l 0 -40 l h f"});
            part.text.clear();
        }
        parts.push_back(std::move(part));
        x += width;
        i = j;
    }
    row.children = std::move(parts);
    row.line = {};
}

} // namespace typiset::flow
