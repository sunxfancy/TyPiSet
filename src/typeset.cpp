#include "pipe_row.hpp"
#include <typiset/article_session.hpp>
#include <map>
#include "boxes.hpp"
#include "pagination_memo.hpp"
#include "line_break.hpp"
#include "hyphen.hpp"
#include "shaping.hpp"
#include "grapheme.hpp"
extern "C" {
#include <SheenBidi.h>
}
#include <numeric>
#include "drawing.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <cmath>
#include <ranges>
#include <stdexcept>
#include <typiset/typiset.hpp>

namespace typiset {
namespace {
// PDF base fonts, ASCII advance widths in thousandths of an em.
// Rows correspond to Times Roman, Bold, Italic and Bold Italic in WinAnsi encoding.
constexpr int widths[4][95] = {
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

int advance(Face face, char c) {
    if (face == Face::mono) {
        return 600;
    }
    return widths[static_cast<int>(face) - 1][c - 32];
}

using namespace flow;
using Fonts = std::vector<FontResource>;

int span_color_at(const Appearance& style, size_t pos) {
    for (const auto& span : style.spans) {
        if (pos >= size_t(span.start) && pos < size_t(span.end) && span.color >= 0) {
            return span.color;
        }
    }
    return style.color;
}

int span_decoration_at(const Appearance& style, size_t pos) {
    for (const auto& span : style.spans) {
        if (pos >= size_t(span.start) && pos < size_t(span.end) && span.decoration) {
            return span.decoration;
        }
    }
    return style.decoration;
}

bool inline_paint(const Appearance& style) {
    return std::ranges::any_of(style.spans, [](const Span& span) {
        return span.color >= 0 || span.decoration;
    });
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
                width += b.appearance.letterSpacing / 1000.;
            }
            if (part.text[k] == ' ') {
                width += b.appearance.wordSpacing / 1000.;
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

#include "unicode_wrap.hpp"

std::vector<Box> wrap(
    const Block& b, int width, int base, const Fonts& fonts, bool bold = false, bool cell = false) {
    const bool centered = b.appearance.alignment == 2 ||
                          (!b.appearance.alignment &&
                           (b.level == 1 || b.role == Role::author || b.role == Role::affiliation));
    const bool ref = b.role == Role::reference;
    const auto face = b.appearance.fontFamily == 2 && !b.appearance.face ? Face::mono
                      : b.appearance.face ? Face(b.appearance.face)
                      : (bold || b.level || b.component.style == NodeStyle::heading) ? Face::bold
                      : (b.component.style == NodeStyle::emphasis || b.role == Role::affiliation ||
                         b.role == Role::keywords)
                          ? Face::italic
                          : Face::roman;
    int size = base;
    if (b.level == 1) {
        size = 2 * base;
    } else if (b.level == 2) {
        size += base / 3;
    } else if (b.level || b.role == Role::author) {
        size += base / 6;
    } else if (ref || b.role == Role::affiliation) {
        size = std::max(6, base - 1);
    }
    if (b.appearance.size) {
        size = b.appearance.size;
    }
    if (!fonts.empty() && (!cell || non_ascii(b.text)) &&
        (b.formulas.empty() || !b.formulas.front().display)) {
        return unicode_wrap(b, width, base, size, face, centered, ref, fonts);
    }
    std::vector<Box> rows;
    auto& text = b.text;
    if (!b.formulas.empty() && b.formulas.front().display) {
        const auto& f = b.formulas.front();
        auto label = f.number ? "(" + std::to_string(f.number) + ")" : "";
        int label_width = 0;
        for (char c : label) {
            label_width += advance(face, c) * size;
        }
        label_width = (label_width + 999) / 1000;
        int available = width - (label.empty() ? 0 : label_width + size);
        if (available <= 0) {
            throw std::runtime_error("no room for equation number");
        }
        auto cuts = flow::split(f, available, size);
        for (size_t i = 1; i < cuts.size(); i++) {
            auto prev = cuts[i - 1];
            auto end = cuts[i];
            int span = end.x - prev.x;
            double scale = std::min(size / 1000., double(available) / span);
            int up = static_cast<int>(std::ceil(scale * f.ascent));
            int down = static_cast<int>(std::ceil(scale * f.descent));
            Line line{0, 0, size, "", face};
            double left = std::min((width - scale * span) / 2, available - scale * span);
            line.runs.push_back({left - scale * prev.x,
                                 scale,
                                 f.paths.substr(prev.offset, end.offset - prev.offset)});
            if (i == 1) {
                line.runs.back().mathSource = f.tex;
                line.runs.back().mathWidth = scale * span;
            }
            if (i + 1 == cuts.size() && !label.empty()) {
                line.runs.push_back({double(width - label_width), 0, label});
            }
            int rise = std::max(size, up) + size / 4;
            rows.push_back({std::move(line),
                            rise + std::max(down, size / 4) + size / 4,
                            i == 1 ? base / 2 : 0,
                            i + 1 < cuts.size(),
                            rise - size});
        }
        return rows;
    }
    std::vector<Face> faces;
    if (!b.appearance.spans.empty()) {
        faces.assign(text.size(), face);
        for (auto span : b.appearance.spans) {
            std::fill(faces.begin() + span.start, faces.begin() + span.end, Face(span.face));
        }
    }
    auto at = [&](size_t pos) {
        return faces.empty() ? face : faces[pos];
    };
    const int hanging = continuation_indent(b.appearance, ref, base, width, size);
    std::vector<size_t> breaks;
    if (b.appearance.balance) {
        const int indent =
            centered ? 0 : std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        size_t formula = 0;
        breaks = balanced_breaks(
            text,
            (width - indent) * 1000,
            (width - hanging) * 1000,
            advance(face, ' ') * size,
            [&](size_t i) {
                return text[i] == 1 ? size * b.formulas.at(formula++).width
                                    : size * advance(at(i), text[i]);
            },
            b.appearance.balance == 2,
            b.appearance.hyphens);
    }
    const auto marks = breaks.empty() ? english::opportunities(b) : std::vector<unsigned char>{};
    size_t formula_index = 0;
    size_t link_index = 0;
    for (size_t start = 0; start < text.size();) {
        int inset = start ? hanging : 0;
        if (!start && !centered) {
            inset = std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        }
        int limit = (width - inset) * 1000;
        HBox h{limit};
        const Glue glue{advance(face, ' ') * size + b.appearance.wordSpacing, size * 350, size * 60};
        size_t end = start;
        size_t preferred = start;
        size_t separator = start;
        size_t discretionary = start;
        size_t probe = formula_index;
        const auto planned = b.appearance.whiteSpace || breaks.empty() ? text.size()
                                                                      : breaks.at(rows.size());
        while (end < planned) {
            const auto c = text[end];
            if (!marks.empty() && marks[end] && end >= start + 2 && at(end) == at(end - 1) &&
                size * advance(at(end - 1), '-') <= limit - h.used) {
                discretionary = end;
            }
            Atom atom{c == 1     ? std::min(limit, size * b.formulas.at(probe++).width)
                      : c == ' ' ? glue.natural
                                 : size * advance(at(end), c),
                      c == ' '};
            if (end > start) {
                atom.advance += b.appearance.letterSpacing;
            }
            if (!h.append(atom)) {
                break;
            }
            if (atom.space) {
                preferred = end;
            } else if (end + 1 < planned && separator_break(c, text[end + 1])) {
                separator = end + 1;
            }
            ++end;
        }
        if (end == start) {
            throw std::runtime_error("article column too narrow");
        }
        bool insert = false;
        if (b.appearance.whiteSpace) {
            end = planned;
        } else if (end < text.size() && text[end] != ' ') {
            if (discretionary > preferred && discretionary > separator) {
                end = discretionary;
                insert = true;
            } else if (preferred > start) {
                end = preferred;
            } else if (separator > start) {
                end = separator;
            }
        }
        size_t offset = start;
        auto s = text.substr(start, end - start);
        if (insert) {
            s += '-';
        }
        if (b.appearance.whiteSpace != 2) {
            while (!s.empty() && s.back() == ' ') {
                s.pop_back();
            }
        }
        start = end;
        if (b.appearance.whiteSpace != 2) {
            while (start < text.size() && text[start] == ' ') {
                ++start;
            }
        }
        if (s.empty()) {
            continue;
        }
        int used = 0;
        probe = formula_index;
        size_t cursor = offset;
        for (char c : s) {
            used += c == 1 ? std::min(limit, size * b.formulas.at(probe++).width)
                           : size * advance(at(cursor), c);
            if (c == ' ') {
                used += b.appearance.wordSpacing;
            }
            if (cursor > offset) {
                used += b.appearance.letterSpacing;
            }
            ++cursor;
        }
        auto spaces = std::count(s.begin(), s.end(), ' ');
        double extra = 0;
        if (justify_text(b, centered, ref) && start < text.size() && spaces) {
            extra = b.appearance.alignment == 4
                        ? double(limit - used) / (1000. * double(spaces))
                        : glue.adjustment(limit - used, static_cast<int>(spaces));
        }
        extra += b.appearance.wordSpacing / 1000.;
        if (centered) {
            inset += (limit - used) / 2000;
        } else if (b.appearance.alignment == 3) {
            inset += std::max(0, (limit - used) / 1000);
        }
        int gap = rows.empty() ? (b.level ? base : base / 2) : 0;
        // Intersect ordered spans with this line. Count the same glyph advances,
        // justified spaces and scaled inline formula widths as the text renderer.
        std::vector<LinkArea> areas;
        while (link_index < b.links.size() && size_t(b.links[link_index].end) <= offset) {
            ++link_index;
        }
        if (link_index < b.links.size() && size_t(b.links[link_index].start) < offset + s.size()) {
            size_t index = link_index;
            size_t formula = formula_index;
            double x = 0;
            for (size_t i = 0; i < s.size() && index < b.links.size(); ++i) {
                const auto& link = b.links[index];
                if (offset + i >= size_t(link.start) && (!i || offset + i == size_t(link.start))) {
                    areas.push_back({x, x, link.target});
                }
                x += s[i] == 1
                         ? std::min(limit, size * b.formulas.at(formula++).width) / 1000.
                         : advance(at(offset + i), s[i]) * size / 1000. + (s[i] == ' ' ? extra : 0);
                if (i + 1 < s.size()) {
                    x += b.appearance.letterSpacing / 1000.;
                }
                if (offset + i >= size_t(link.start)) {
                    areas.back().right = x;
                }
                if (offset + i + 1 == size_t(link.end)) {
                    ++index;
                }
            }
        }
        const int height = line_height(b.appearance, size, size + (size + 3) / 4, rows.size());
        if (insert || !faces.empty() || probe != formula_index || b.appearance.letterSpacing) {
            Line line{inset, 0, size, "", face, extra};
            line.links = std::move(areas);
            if (insert && faces.empty() && probe == formula_index) {
                line.text = s;
            }
            double x = 0;
            int up = size;
            int down = height - size;
            const auto source_length = s.size() - (insert ? 1 : 0);
            for (size_t i = 0; i < source_length;) {
                if (s[i] == 1) {
                    auto& f = b.formulas.at(formula_index++);
                    double scale = std::min(size / 1000., limit / (1000. * f.width));
                    line.runs.push_back({x, scale, f.paths});
                    line.runs.back().mathSource = f.tex;
                    line.runs.back().mathWidth = scale * f.width;
                    x += scale * f.width;
                    if (i + 1 < source_length) {
                        x += b.appearance.letterSpacing / 1000.;
                    }
                    up = std::max(up, static_cast<int>(std::ceil(scale * f.ascent)) + 1);
                    down = std::max(down, static_cast<int>(std::ceil(scale * f.descent)) + 1);
                    ++i;
                } else if (b.appearance.letterSpacing) {
                    auto current = at(offset + i);
                    line.runs.push_back({x, 0, s.substr(i, 1), int(current)});
                    x += advance(current, s[i]) * size / 1000. + (s[i] == ' ' ? extra : 0);
                    if (i + 1 < source_length) {
                        x += b.appearance.letterSpacing / 1000.;
                    }
                    ++i;
                } else {
                    auto first = i;
                    auto origin = x;
                    auto current = at(offset + i);
                    while (i < source_length && s[i] != 1 && at(offset + i) == current) {
                        x += advance(current, s[i]) * size / 1000. + (s[i] == ' ' ? extra : 0);
                        ++i;
                    }
                    line.runs.push_back({origin, 0, s.substr(first, i - first), int(current)});
                }
            }
            if (insert) {
                if (source_length) {
                    x += b.appearance.letterSpacing / 1000.;
                }
                line.runs.push_back({x, 0, "-", int(at(end - 1))});
                line.runs.back().discretionaryHyphen = true;
            }
            rows.push_back({std::move(line), up + down, gap, b.level != 0, up - size});
            paint_inline_line(rows.back(), b, offset, s, size);
            continue;
        }
        rows.push_back({{inset, 0, size, s, face, extra}, height, gap, b.level != 0});
        rows.back().line.links = std::move(areas);
        paint_inline_line(rows.back(), b, offset, s, size);
    }
    paragraph_breaks(rows, b.appearance);
    return rows;
}

// Link offsets address the encoded row, whereas wrap() measures a trimmed
// cell with Markdown escapes removed. Translate each span once, before wrapping.
Block table_cell(const Block& row, size_t begin, size_t end, size_t& link_index) {
    while (begin < end && row.text[begin] == ' ') {
        ++begin;
    }
    while (end > begin && row.text[end - 1] == ' ') {
        --end;
    }
    Block cell{};
    cell.appearance.letterSpacing = row.appearance.letterSpacing;
    cell.text.reserve(end - begin);
    for (size_t i = begin; i < end; ++i) {
        if (link_index < row.links.size() && size_t(row.links[link_index].start) == i) {
            const auto& link = row.links[link_index++];
            const int offset = static_cast<int>(cell.text.size());
            cell.links.push_back({offset, offset + link.end - link.start, link.target});
        }
        if (row.component.command.empty() && row.text[i] == '\\' && i + 1 < end &&
            row.text[i + 1] == '|') {
            ++i;
        }
        cell.text += row.text[i];
    }
    return cell;
}

#include "grid.hpp"

// Cells use the same paragraph and inline-math layout as the body.
// The grid row stays together at a column boundary.
Box grid_row(const Block& b,
             int width,
             int base,
             bool last,
             const Fonts& fonts,
             std::string_view alignment = {},
             const Appearance* table_style = nullptr) {
    const bool header = b.role == Role::tableHead;
    const bool plain = b.component.command.empty();
    int n = static_cast<int>(plain ? pipe_count(b.text)
                                   : std::count(b.text.begin(), b.text.end(), '|')) -
            1;
    if (n < 1 || (!alignment.empty() && alignment.size() != static_cast<size_t>(n))) {
        throw std::runtime_error("invalid table column count");
    }
    int pitch = width / n;
    int size = std::max(6, base - 1);
    if (pitch < 2 * size) {
        throw std::runtime_error("table columns too narrow for target");
    }
    int padding = std::max(2, size / 3);
    const auto& look = table_style ? *table_style : b.appearance;
    const int vertical = look.tableRowPadding < 0 ? padding : look.tableRowPadding;
    Box row{{}, 0, header ? base / 2 : 0, header};
    size_t cursor = 1;
    size_t link_index = 0;
    size_t formula = 0;
    for (int col = 0; col < n; col++) {
        auto end = plain ? next_pipe(b.text, cursor) : b.text.find('|', cursor);
        auto cell = table_cell(b, cursor, end, link_index);
        cursor = end + 1;
        if (cell.text.empty()) {
            continue;
        }
        if (!alignment.empty()) {
            const char mode = alignment[col];
            cell.appearance.alignment = mode == 'r' ? 3 : mode == 'c' ? 2 : mode == 'l' ? 1 : 0;
        }
        for (char c : cell.text) {
            if (c == 1) {
                cell.formulas.push_back(b.formulas.at(formula++));
            }
        }
        int y = vertical;
        for (auto& line : wrap(cell, pitch - padding * 2, size, fonts, header, true)) {
            int shift = 0;
            if (!b.component.command.empty() && col > 0 && line.line.runs.empty()) {
                int measure = 0;
                for (char c : line.line.text) {
                    measure += advance(line.line.face, c) * size;
                }
                shift = std::max(0, pitch - 2 * padding - (measure + 999) / 1000);
            }
            line.line.color = look.color;
            line.place(row.children, padding + pitch * col + shift, y);
            y += line.height;
        }
        row.height = std::max(row.height, y + vertical);
    }
    if (row.children.empty()) {
        throw std::runtime_error("empty table row");
    }
    auto rule = [&](int y) {
        Line l{0, y, base, "", Face::roman};
        auto x = std::to_string(width * 100);
        l.runs.push_back({0, .01, "0 0 m " + x + " 0 l " + x + " 45 l 0 45 l h f"});
        row.children.push_back(std::move(l));
    };
    if (header) {
        rule(1);
    }
    if (header || last || b.component.command.empty()) {
        rule(row.height);
    }
    return row;
}

Box drawing_box(const Block& b, int width, int base, int capacity, const Fonts& fonts) {
    Drawing drawing(b.text);
    double scale = std::min({double(width) / drawing.width,
                             double(std::max(1, capacity - base * 3)) / drawing.height,
                             1.3});
    int left = (width - int(drawing.width * scale)) / 2;
    Box result{{}, int(std::ceil(scale * drawing.height)), base / 2, false};
    std::ostringstream path;
    path.imbue(std::locale::classic());
    for (auto& [op, x, y, u, v, label] : drawing.items) {
        if (op == "text" && non_ascii(label)) {
            Block temp{0, label};
            int slot = std::max(1, int(u * scale));
            int size =
                std::min(b.appearance.size ? b.appearance.size : base, int(std::round(13 * scale)));
            for (; size >= 5; --size) {
                auto lines =
                    unicode_wrap(temp, slot, size, size, Face::roman, true, false, fonts, true);
                if (lines.size() != 1) {
                    continue;
                }
                auto& line = lines.front().line;
                line.x += left + int(x * scale) - slot / 2;
                line.y = int(y * scale) + size / 3;
                result.children.push_back(std::move(line));
                break;
            }
            if (size < 5) {
                throw std::runtime_error("drawing label too long for target: " + label);
            }
            continue;
        }
        if (op == "text") {
            int units = 0;
            for (char ch : label) {
                units += advance(Face::roman, ch);
            }
            int size =
                std::min(b.appearance.size ? b.appearance.size : base, int(std::round(13 * scale)));
            size = std::min(size, int(u * scale * 1000 / std::max(1, units)));
            if (size < 5) {
                throw std::runtime_error("drawing label too long for target: " + label);
            }
            int dx = int(x * scale - units * size / 2000.);
            result.children.push_back(
                {left + dx, int(y * scale) + size / 3, size, label, Face::roman});
            continue;
        }
        path << (op == "grid" ? "0.82 G 0.6 w " : "0.09 0.24 0.36 RG 1.45 w ");
        if (op == "fill" || op == "box") {
            path << (op == "fill" ? "0.07 0.42 0.53 rg " : "0.93 0.97 0.98 rg ") << x << " " << -v
                 << " " << u - x << " " << v - y << " re " << (op == "fill" ? "f " : "B ");
        } else if (op == "diamond") {
            int mx = (x + u) / 2;
            int my = -(y + v) / 2;
            path << "1 0.94 0.78 rg " << x << " " << my << " m " << mx << " " << -y << " l " << u
                 << " " << my << " l " << mx << " " << -v << " l h B ";
        } else {
            path << x << " " << -y << " m " << u << " " << -v << " l S ";
            if (op == "arrow") {
                path << "0.09 0.24 0.36 rg " << u << " " << -v << " m " << u - 4 << " " << 6 - v
                     << " l " << u + 4 << " " << 6 - v << " l h f ";
            }
        }
    }
    Line layer{left, 0, base, "", Face::roman};
    layer.runs.push_back({0, scale, path.str()});
    result.children.insert(result.children.begin(), std::move(layer));
    return result;
}

// Measure numeric return labels with the same shaping as their text.
// The synthetic destination refers to the first visible callout.
void add_return_link(Block& block) {
    if (!block.text.starts_with('[') || block.component.anchor.empty()) {
        return;
    }
    const auto marker = block.text.find_first_not_of("0123456789", 1);
    if (marker > 1 && marker < 12 && block.text.compare(marker, 2, "] ") == 0 &&
        (block.links.empty() || block.links.front().start > int(marker))) {
        block.links.insert(block.links.begin(),
                           LinkSpan{0, int(marker + 1), "@" + block.component.anchor});
    }
}

std::vector<Box>
make_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts) {
    if (b.component.style == NodeStyle::code) {
        if (non_ascii(b.text)) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            auto rows = unicode_wrap(
                b, content_width(b.appearance, width), base, size, Face::roman, false, false, fonts);
            const int left = left_inset(b.appearance, width);
            for (auto& row : rows) {
                row.line.x += left;
            }
            return rows;
        }
        int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
        int inset = left_inset(b.appearance, width);
        const int tracking = b.appearance.letterSpacing;
        const int char_milli = size * 600 + tracking;
        int chars = content_width(b.appearance, width) * 1000 / std::max(1, char_milli);
        if (chars < 1) {
            throw std::runtime_error("listing column too narrow");
        }
        std::vector<Box> rows;
        const auto separator = b.text.find("  ", b.text.find_first_not_of(' '));
        const int gutter = separator < 10 ? static_cast<int>(separator) + 2 : 4;
        for (size_t pos = 0; pos < b.text.size();) {
            int hanging = pos ? std::min(gutter, chars / 3) : 0;
            size_t length = std::min(b.text.size() - pos, size_t(chars - hanging));
            // Keep identifiers intact when possible. A long token still makes progress.
            if (pos + length < b.text.size() && b.text[pos + length] != ' ') {
                auto chunk = std::string_view(b.text).substr(pos, length);
                const auto space = chunk.rfind(' ');
                const auto start = pos ? 0U : std::min(chunk.size(), size_t(gutter));
                if (space != chunk.npos && chunk.find_first_not_of(' ', start) < space) {
                    length = space + 1;
                }
            }
            auto fragment = b.text.substr(pos, length);
            pos += fragment.size();
            const double hang = hanging * char_milli / 1000.;
            Line line{inset + int(hang), 0, size, fragment, Face::mono};
            if (tracking) {
                double pen = 0;
                for (char c : fragment) {
                    line.runs.push_back({pen, 0, std::string(1, c), int(Face::mono)});
                    pen += char_milli / 1000.;
                }
            }
            line.color = b.appearance.color;
            rows.push_back({std::move(line),
                            line_height(b.appearance, size, size + 3, rows.size()),
                            0,
                            false});
        }
        return rows;
    }
    if (b.component.style == NodeStyle::drawing) {
        const int left = left_inset(b.appearance, width);
        auto box = drawing_box(b, content_width(b.appearance, width), base, capacity, fonts);
        box.line.x += left;
        for (auto& child : box.children) {
            child.x += left;
        }
        return {box};
    }
    if (b.role == Role::tableRow || b.role == Role::tableHead) {
        const int left = left_inset(b.appearance, width);
        const int inner = content_width(b.appearance, width);
        auto row = grid_row(b, inner, b.appearance.size ? b.appearance.size + 1 : base, last, fonts);
        row.line.x += left;
        for (auto& child : row.children) {
            child.x += left;
        }
        return {row};
    }
    if (b.role != Role::figure) {
        int dx = left_inset(b.appearance, width, b.component.indent * base);
        int inner = content_width(b.appearance, width, b.component.indent * base);
        auto rows = [&] {
            if (b.role == Role::reference && b.component.anchor.starts_with("bib:")) {
                Block reference = b;
                // A self-link marks a structured publication year. Numeric
                // references instead have a generated bracketed prefix.
                auto year =
                    std::ranges::find(reference.links, b.component.anchor, &LinkSpan::target);
                if (year != reference.links.end()) {
                    year->target.insert(0, 1, '@');
                } else {
                    add_return_link(reference);
                }
                return wrap(reference, inner, base, fonts);
            }
            return wrap(b, inner, base, fonts);
        }();
        for (auto& row : rows) {
            row.line.x += dx;
            // Draw nesting guides as separate vector fragments. Text keeps its own
            // baseline and reference rectangles, even when a step wraps or moves.
            if (b.component.command.ends_with(".algorithm") && b.component.indent > 1 &&
                (b.component.style == NodeStyle::step ||
                 b.component.style == NodeStyle::emphasis)) {
                auto& text = row.line;
                text.y = text.size + row.rise;
                row.children.push_back(std::move(text));
                Line guides{0, 0, base, "", Face::roman};
                for (int depth = 1; depth < b.component.indent; ++depth) {
                    int x = depth * dx / b.component.indent;
                    std::string path =
                        "0.62 0.71 0.75 RG 0.55 w 0 0 m 0 -" + std::to_string(row.height) + " l S";
                    guides.runs.push_back({double(x), 1, std::move(path)});
                }
                row.children.push_back(std::move(guides));
            }
            if (b.component.style == NodeStyle::heading) {
                row.avoidAfter = true;
            }
        }
        if (!rows.empty() && b.component.style == NodeStyle::heading) {
            rows.front().gap = base;
        }
        return rows;
    }
    Box box{{}, 0, base / 2, false};
    const int left = left_inset(b.appearance, width);
    const int inner = content_width(b.appearance, width);
    auto caption = wrap(b, inner, std::max(6, base - 1), fonts);
    const int gap = b.appearance.captionGap < 0 ? base / 2 : b.appearance.captionGap;
    int reserved = gap;
    for (auto& line : caption) {
        reserved += line.height;
    }
    if (reserved >= capacity) {
        throw std::runtime_error("figure caption too tall");
    }
    auto& img = b.image;
    auto scale = std::min((inner * b.component.widthPercent / 100.) / img.width,
                          double(capacity - reserved) / img.height);
    Line item{0, 0, base, ""};
    item.image = img;
    item.drawWidth = std::max(1, int(img.width * scale));
    item.drawHeight = std::max(1, int(img.height * scale));
    item.x = left + (inner - item.drawWidth) / 2;
    const int image_height = item.drawHeight + gap;
    box.height = b.component.captionTop ? 0 : image_height;
    for (auto& line : caption) {
        line.place(box.children, left, box.height);
        box.height += line.height;
    }
    if (b.component.captionTop) {
        item.y = box.height + gap;
        box.height += image_height;
        box.children.push_back(std::move(item));
    } else {
        box.children.insert(box.children.begin(), std::move(item));
    }
    std::vector<Box> out;
    out.push_back(std::move(box));
    return out;
}

bool ink_line(const Line& line) {
    if (line.drawWidth) {
        return false;
    }
    if (!line.text.empty()) {
        return true;
    }
    return std::ranges::any_of(line.runs, [](const Run& run) { return run.scale == 0; });
}

void underline_line(Line& line) {
    if (!ink_line(line)) {
        return;
    }
    if (line.runs.empty() && !line.text.empty()) {
        line.runs.push_back({0, 0, line.text, int(line.face)});
        line.text.clear();
    }
    double ink = 0;
    for (const auto& run : line.runs) {
        if (run.scale == 0) {
            ink = std::max(ink, run.offset + double(run.content.size()) * line.size * 0.5);
        } else if (run.mathWidth > 0) {
            ink = std::max(ink, run.offset + run.mathWidth);
        }
    }
    const auto x2 = std::to_string(std::max(1, int(ink * 100)));
    line.runs.push_back({0, .01, "0 -80 m " + x2 + " -80 l " + x2 + " -40 l 0 -40 l h f"});
}

void decorate_box(Box& row, const Appearance& style, int width, int extra = 0) {
    if (style.color != -1) {
        row.line.color = style.color;
        for (auto& child : row.children) {
            if (ink_line(child) && child.color < 0) {
                child.color = style.color;
            }
        }
    }
    const int left = left_inset(style, width, extra);
    const int right = right_inset(style, width);
    const int band = std::max(1, width - left - right);
    auto fill_line = [&](int height, int baseline, int text_size) {
        Line fill{left, baseline, std::max(1, text_size), "", Face::roman};
        fill.color = style.background;
        const auto w = std::to_string(band * 100);
        const auto ascent = std::to_string(std::max(1, text_size) * 100);
        const auto down = std::to_string(std::max(0, height - std::max(1, text_size)) * 100);
        fill.runs.push_back({0,
                             .01,
                             "0 -" + down + " m " + w + " -" + down + " l " + w + " " + ascent +
                                 " l 0 " + ascent + " l h f"});
        return fill;
    };
    if (row.children.empty()) {
        if (style.decoration == 1) {
            underline_line(row.line);
        }
        if (style.background >= 0 || style.borderWidth > 0) {
            const int baseline = row.line.size + row.rise;
            if (style.background >= 0) {
                row.children.push_back(fill_line(row.height, baseline, row.line.size));
            }
            row.line.y = baseline;
            row.children.push_back(row.line);
            row.line = {};
        }
    } else {
        if (style.background >= 0) {
            const int baseline =
                row.children.front().y ? row.children.front().y : row.children.front().size;
            row.children.insert(row.children.begin(),
                                fill_line(row.height, baseline, row.children.front().size));
        }
        if (style.decoration == 1) {
            for (auto& child : row.children) {
                underline_line(child);
            }
        }
    }
    if (style.borderWidth > 0 && !row.children.empty()) {
        const int baseline =
            row.children.front().y ? row.children.front().y : row.children.front().size;
        Line border{std::max(0, left - style.borderWidth),
                    baseline,
                    std::max(1, row.children.front().size),
                    "",
                    Face::roman};
        border.color = style.borderColor >= 0 ? style.borderColor
                                              : (style.color >= 0 ? style.color : 0);
        const auto w = std::to_string((band + 2 * style.borderWidth) * 100);
        const auto h = std::to_string(std::max(1, row.height) * 100);
        const auto t = std::to_string(style.borderWidth * 100);
        border.runs.push_back(
            {0, .01, "0 0 m " + w + " 0 l " + w + " " + t + " l 0 " + t + " l h f"});
        border.runs.push_back(
            {0, .01, "0 " + h + " m " + w + " " + h + " l " + w + " " +
                         std::to_string(std::max(1, row.height) * 100 + style.borderWidth * 100) +
                         " l 0 " +
                         std::to_string(std::max(1, row.height) * 100 + style.borderWidth * 100) +
                         " l h f"});
        row.children.insert(row.children.begin(), std::move(border));
    }
}

void apply_block_spacing(std::vector<Box>& rows, const Appearance& style) {
    if (rows.empty()) {
        return;
    }
    const int pad_top = padding_or_zero(style.paddingTop);
    const int pad_bottom = padding_or_zero(style.paddingBottom);
    if (style.marginTop >= 0) {
        rows.front().gap = style.marginTop + pad_top;
    } else {
        rows.front().gap += pad_top;
    }
    rows.back().after = std::max(0, style.marginBottom) + pad_bottom;
}

void shift_box(Box& row, int left) {
    if (!left) {
        return;
    }
    row.line.x += left;
    for (auto& child : row.children) {
        child.x += left;
    }
}

std::vector<Box>
block_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts) {
    auto rows = make_boxes(b, width, base, capacity, last, fonts);
    apply_block_spacing(rows, b.appearance);
    for (auto& row : rows) {
        decorate_box(row, b.appearance, width, b.component.indent * base);
    }
    return rows;
}

// Align every relation on the same axis, reserving a right-hand number lane.
// Split only the right side and attach the number to its last fragment.
void aligned_boxes(flow::VBox& body,
                   const std::vector<Block>& blocks,
                   size_t begin,
                   size_t end,
                   int width,
                   int base) {
    const auto& head = blocks[begin].appearance;
    const int track = width;
    const int left = left_inset(head, track);
    width = content_width(head, track);
    int size = head.size ? head.size : base;
    int lhs = 0;
    int rhs = 0;
    int labels = 0;
    for (auto i = begin; i < end; ++i) {
        const auto& f = blocks[i].formulas;
        if (f.size() == 2) {
            lhs = std::max(lhs, f.front().width);
        }
        rhs = std::max(rhs, f.back().width);
        if (f.back().number) {
            labels = std::max(labels, int(std::to_string(f.back().number).size()));
        }
    }
    const int label_width = (size * (labels * 500 + 666) + 999) / 1000;
    const int room = labels ? width - label_width - size : width;
    if (room < 2 * size) {
        throw std::runtime_error("equation column too narrow");
    }
    const double gap = size * .32;
    const double left_scale = std::min(size / 1000., room * .43 / lhs);
    const double left_width = lhs * left_scale;
    const int margin = std::max(0, int((room - left_width - gap - rhs * size / 1000.) / 2));
    const double axis = margin + left_width + gap;
    const int available = int(room - axis);
    for (auto i = begin; i < end; ++i) {
        const auto& block = blocks[i];
        const auto& b = block.formulas.back();
        const bool continues = i + 1 < end && blocks[i + 1].formulas.size() == 1;
        auto cuts = flow::split(b, available, size);
        for (size_t j = 1; j < cuts.size(); ++j) {
            auto prev = cuts[j - 1];
            auto next = cuts[j];
            const double scale = std::min(size / 1000., double(available) / (next.x - prev.x));
            Line line{0, 0, size, "", Face::roman};
            line.color = block.appearance.color;
            double up = std::max(double(size), scale * b.ascent);
            double down = std::max(size * .25, scale * b.descent);
            if (j == 1) {
                line.anchor = block.component.anchor;
            }
            if (j == 1 && block.formulas.size() == 2) {
                const auto& a = block.formulas.front();
                line.runs.push_back({axis - gap - left_scale * a.width, left_scale, a.paths});
                line.runs.back().mathSource = a.tex;
                line.runs.back().mathWidth = left_scale * a.width;
                up = std::max(up, left_scale * a.ascent);
                down = std::max(down, left_scale * a.descent);
            }
            line.runs.push_back({axis - prev.x * scale,
                                 scale,
                                 b.paths.substr(prev.offset, next.offset - prev.offset)});
            if (j == 1) {
                line.runs.back().mathSource = b.tex;
                line.runs.back().mathWidth = scale * (next.x - prev.x);
            }
            const bool last = j + 1 == cuts.size();
            if (last && b.number) {
                auto num = std::to_string(b.number);
                double w = size * (static_cast<double>(num.size()) * .5 + .666);
                line.runs.push_back({width - w, 0, "(" + num + ")"});
            }
            int rise = int(std::ceil(up)) + size / 4;
            Box row{std::move(line),
                    rise + int(std::ceil(down)) + size / 4,
                    j == 1 ? size / 3 : 0,
                    !last || continues,
                    rise - size};
            shift_box(row, left);
            decorate_box(row, block.appearance, track);
            if (i == begin && j == 1) {
                const int pad_top = padding_or_zero(block.appearance.paddingTop);
                if (block.appearance.marginTop >= 0) {
                    row.gap = block.appearance.marginTop + pad_top;
                } else {
                    row.gap += pad_top;
                }
            }
            body.append(std::move(row));
        }
    }
}

static const Block& resolve_style(const Block& source, Target target, Block& scratch) {
    if (source.appearance.rules.empty() && source.appearance.weight < 0 &&
        source.appearance.slant < 0) {
        return source;
    }
    scratch = source;
    scratch.appearance = source.appearance.resolved(target);
    return scratch;
}

// One row of panels is indivisible. At smaller widths reflow into more rows.
std::vector<Box> panel_rows(const Document& doc,
                            size_t start,
                            int width,
                            int base,
                            int capacity,
                            Target target,
                            const Block& first,
                            int caption_height) {
    const int count = doc.blocks.at(start).component.panelCount;
    int columns = std::min(count, std::max(1, (width + base) / (15 * base)));
    const auto& style = first.appearance;
    if (style.panelColumns) {
        columns = std::min(count, style.panelColumns);
    } else if (count == 4 && columns == 3) {
        columns = 2;
    }
    std::vector<Box> rows;
    for (int i = 0; i < count; i += columns) {
        const int n = std::min(count - i, columns);
        const int pitch = (width + base) / columns;
        if (pitch <= base) {
            throw std::runtime_error("panel columns too narrow");
        }

        // Divide only the available content width. Keep the original gutters
        // and the centered footprint of a partially occupied final row.
        int total = 0;
        std::vector<int> edges{0};
        for (int col = 0; col < n; ++col) {
            const int weight =
                i + col == 0
                    ? style.panelWeight
                    : doc.blocks.at(start + i + col).appearance.resolved(target).panelWeight;
            if (weight < 1 || weight > 100) {
                throw std::runtime_error("invalid panel weight");
            }
            total += weight;
            edges.push_back(total);
        }
        for (auto& edge : edges) {
            edge = edge * (pitch - base) * n / total;
        }

        struct Cell {
            Box box;
            int captionY;
        };

        std::vector<Cell> cells;
        cells.reserve(n);
        int baseline = 0;
        int below = 0;
        const int row_capacity = i == 0 ? capacity - caption_height : capacity;
        Box row{{}, 0, base / 2, false};
        for (int col = 0; col < n; ++col) {
            Block scratch{};
            const auto& panel =
                i + col == 0 ? first
                             : resolve_style(doc.blocks.at(start + i + col), target, scratch);
            const int cell_width = edges[col + 1] - edges[col];
            if (cell_width < 1) {
                throw std::runtime_error("panel weight leaves no room for image");
            }
            auto items = block_boxes(panel, cell_width, base, capacity, true, doc.fonts);
            // Only reduce the image when a full-height first row would
            // strand its heading. Preserve the subcaption and aspect ratio.
            const auto& full = items.front();
            const auto& image =
                panel.component.captionTop ? full.children.back() : full.children.front();
            if (full.height > row_capacity && full.height - image.drawHeight < row_capacity) {
                items = block_boxes(panel, cell_width, base, row_capacity, true, doc.fonts);
            }
            auto& box = items.front();
            box.children.front().anchor = panel.component.anchor;
            row.height = std::max(row.height, box.height);
            // The first text line defines the caption baseline on either side.
            int y = 0;
            if (style.panelAlign == 3 && box.children.size() >= 2) {
                y = box.children[panel.component.captionTop ? 0 : 1].y;
                baseline = std::max(baseline, y);
            }
            if (style.panelAlign == 3) {
                below = std::max(below, box.height - y);
            }
            cells.push_back({std::move(box), y});
        }
        // Never force a row taller than the available column.
        const bool align_captions = style.panelAlign == 3 && baseline + below <= row_capacity;
        if (align_captions) {
            row.height = baseline + below;
        }
        for (int col = 0; col < n; ++col) {
            auto& [box, caption_y] = cells[col];
            int offset = 0;
            if (align_captions) {
                offset = baseline - caption_y;
            } else if (style.panelAlign == 1 || style.panelAlign == 2) {
                offset = (row.height - box.height) / (style.panelAlign == 1 ? 2 : 1);
            }
            for (auto& child : box.children) {
                child.y += offset;
                child.x += edges[col] + col * base + (columns - n) * pitch / 2;
                row.children.push_back(std::move(child));
            }
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

struct PageGeometry {
    Profile profile;
    int content_width;
    int column_gap;
    int column_width;
    int bottom;
    int available_height;

    PageGeometry(Profile p, int gap)
        : profile(p), content_width(p.target.width - p.left_margin() - p.right_margin() - p.gutter),
          column_gap(gap), column_width((content_width - column_gap * (p.columns - 1)) / p.columns),
          bottom(p.target.height - std::max(p.bottom_margin(), p.size * 2)),
          available_height(bottom - p.margin) {
        if (column_width < 1) {
            throw std::runtime_error("column gap exceeds page width");
        }
        if (available_height < p.size * 3) {
            throw std::runtime_error("article page too short");
        }
    }

    int left(size_t page_number) const {
        return profile.left_margin() + (page_number % 2 ? profile.gutter : 0);
    }
};

int balanced_height(const flow::VBox& body, size_t at, int capacity, int columns) {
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
            throw std::runtime_error("front matter too tall");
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
            int note_top = page.bottom - row.noteHeight;
            if (note_top < top) {
                throw std::runtime_error("front matter footnotes overlap the byline");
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
    flow::PaginationPass pass(memo, body, page.profile.columns);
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
            capacity = balanced_height(body, at, capacity, page.profile.columns);
        }
        for (int c = 0; c < page.profile.columns && at < body.size(); ++c) {
            if (saved && !plan.ends[c]) {
                break;
            }
            const auto end = saved ? start + plan.ends[c] : body.fit_column(at, capacity);
            if (!saved && c > 0 && end == at) {
                break;
            }
            if (end <= at || end > body.size()) {
                throw std::runtime_error("article content does not fit: col " + std::to_string(c) +
                                         " capacity " + std::to_string(capacity) + " from " +
                                         std::to_string(at) + " to " + std::to_string(end) +
                                         " cached " + std::to_string(saved != nullptr));
            }
            plan.ends[c] = end - start;
            bottom = std::max(bottom,
                              body.place(result.pages.back(),
                                         at,
                                         end,
                                         page.left(result.pages.size()) +
                                             c * (page.column_width + page.column_gap),
                                         top,
                                         limit,
                                         page.column_width,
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

// Running heads are margin furniture. Derive them after pagination so they
// cannot change the flow, duplicate a destination or introduce a new outline.
std::string running_text(const Document& doc, std::string_view anchor) {
    for (const auto& block : doc.blocks) {
        if (block.component.anchor == anchor) {
            return block.text;
        }
    }
    return {};
}

void add_running_heads(Layout& result,
                       const Document& doc,
                       const PageGeometry& geometry,
                       int mode) {
    const auto& p = geometry.profile;
    if (!mode || p.margin < 12 || (mode < 3 && result.pages.size() < 2)) {
        return;
    }
    if (mode >= 3) {
        const auto left = running_text(doc, "run:left");
        const auto right = running_text(doc, "run:right");
        const int size = std::clamp(p.size - 2, 6, 9);
        for (size_t n = 0; n < result.pages.size(); ++n) {
            if (mode == 3 && !n) {
                continue;
            }
            auto& lines = result.pages[n];
            const int baseline = std::max(size + 2, p.margin / 2);
            const int origin = geometry.left(n + 1);
            if (!left.empty()) {
                Line head{origin, baseline, size, left, Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
            std::string tail = mode == 4 ? std::to_string(n + 1) : right;
            if (!tail.empty()) {
                int width = 0;
                for (unsigned char c : tail) {
                    if (c >= 32 && c <= 126) {
                        width += advance(Face::roman, static_cast<char>(c)) * size;
                    }
                }
                Line head{origin + geometry.content_width - (width + 999) / 1000,
                          baseline,
                          size,
                          std::move(tail),
                          Face::roman};
                lines.insert(lines.begin(), std::move(head));
            }
        }
        return;
    }
    size_t current = 0;
    size_t measured = doc.blocks.size();
    Line head{};
    bool fits = false;
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        auto source = current;
        bool found = false;
        if (mode == 2) {
            for (const auto& line : lines) {
                if (line.headingLevel != 1) {
                    continue;
                }
                current = line.headingSource;
                if (!found) {
                    source = current;
                }
                found = true;
            }
        }
        if (!n) {
            continue;
        }
        if (measured != source) {
            measured = source;
            fits = false;
            Block label{};
            label.text = doc.blocks.at(source).text;
            label.formulas = doc.blocks[source].formulas;
            label.appearance.alignment = 2;
            // Keep the entire title legible. Leave a tight margin empty
            // instead of overlapping content or cutting a shaping cluster.
            for (int size = std::clamp(p.size - 2, 6, 10); size >= 6; --size) {
                label.appearance.size = size;
                auto rows = wrap(label, geometry.content_width, p.size, doc.fonts);
                if (rows.size() != 1 || rows.front().height + 2 > p.margin) {
                    continue;
                }
                auto& row = rows.front();
                head = std::move(row.line);
                head.y = (p.margin - row.height) / 2 + row.rise + size;
                fits = true;
                break;
            }
        }
        if (fits) {
            lines.insert(lines.begin(), head);
            lines.front().x += geometry.left(n + 1);
        }
    }
}

void add_page_numbers(Layout& result, const Profile& profile) {
    const auto [w, h] = profile.target;
    const int base = profile.size;
    const int margin = profile.bottom_margin();
    int number = 0;
    for (auto& page : result.pages) {
        auto label = std::to_string(++number);
        int size = std::max(6, base - 2);
        const auto offset = profile.left_margin() - profile.right_margin() +
                            (number % 2 ? profile.gutter : -profile.gutter);
        page.push_back({(w + offset - static_cast<int>(label.size()) * size / 2) / 2,
                        h - std::max(base / 2, margin / 2),
                        size,
                        label,
                        Face::roman});
    }
}
} // namespace

static void attach_footnotes(std::vector<Box>& rows,
                             std::map<std::string, const Block*>& notes,
                             const Document& doc,
                             const PageGeometry& page,
                             int width);

// A byline owns the affiliations up to the next author. Keep each group
// intact, using another column only when both groups have room.
static size_t author_row(const Document& doc,
                         size_t first,
                         const PageGeometry& page,
                         Layout& result,
                         int& top,
                         int& after,
                         flow::PageFooter& footer,
                         std::map<std::string, const Block*>& notes) {
    const auto& blocks = doc.blocks;
    const int gap = page.column_gap;
    const int count =
        std::max(1,
                 std::min(page.profile.columns,
                          (page.content_width + gap) / (18 * page.profile.size + gap)));
    size_t end = first;
    std::vector<size_t> starts;
    while (end < blocks.size() && blocks[end].role == Role::author &&
           starts.size() < static_cast<size_t>(count)) {
        starts.push_back(end++);
        while (end < blocks.size() && blocks[end].role == Role::affiliation) {
            ++end;
        }
    }
    if (end == first + 1) {
        return first;
    }
    const int columns = static_cast<int>(starts.size());
    const int width = (page.content_width + gap) / columns - gap;
    starts.push_back(end);
    Box group{};
    for (int col = 0; col < columns; ++col) {
        int y = 0;
        int previous = 0;
        for (size_t i = starts[col]; i < starts[col + 1]; ++i) {
            Block scratch{};
            const auto& block = resolve_style(blocks[i], page.profile.target, scratch);
            // A grouped byline cannot express an internal forced boundary.
            if (block.appearance.breakBefore || block.appearance.breakAfter >= 2 ||
                block.appearance.groupBefore || block.appearance.groupAfter >= 2) {
                return first;
            }
            auto rows = block_boxes(
                block, width, page.profile.size, page.available_height, true, doc.fonts);
            for (auto& row : rows) {
                if (y == 0) {
                    group.gap = std::max(group.gap, row.gap);
                } else {
                    y += std::max(previous, row.gap);
                }
                if (y + row.height > page.available_height) {
                    return first;
                }
                row.place(group.children, col * (width + gap), y);
                y += row.height;
                previous = row.after;
            }
        }
        group.height = std::max(group.height, y);
        group.after = std::max(group.after, previous);
    }
    std::vector<Box> rows;
    rows.push_back(std::move(group));
    attach_footnotes(rows, notes, doc, page, page.content_width);
    place_front_matter(rows, page, result, top, after, footer);
    return end;
}

namespace {
bool is_paragraph(const Block& block) {
    return block.level == 0 && block.role == Role::normal && block.component.command.empty() &&
           block.component.style == NodeStyle::text && block.image.rgb.empty() &&
           !block.component.panelCount;
}

struct MeasuredParagraph {
    std::vector<flow::Box> lines;
    size_t bytes;
};

struct Measurements {
    size_t budget, retained = 0, reused = 0;
    std::optional<Target> target;
    std::map<size_t, MeasuredParagraph> entries;
    flow::PaginationMemo pagination;

    void erase(size_t index) {
        if (auto it = entries.find(index); it != entries.end()) {
            retained -= it->second.bytes;
            entries.erase(it);
        }
    }

    void remember(size_t index, const std::vector<flow::Box>& rows) {
        // Count logical payload including shaped runs, outlines and links.
        size_t bytes = sizeof(MeasuredParagraph) + sizeof(flow::Box) * rows.size();
        for (const auto& row : rows) {
            if (!row.children.empty()) {
                return;
            }
            const auto& l = row.line;
            bytes += l.text.size() + l.anchor.size() + l.headingText.size() + l.image.rgb.size();
            for (const auto& run : l.runs) {
                bytes += sizeof(Run) + run.content.size() + run.mathSource.size();
            }
            for (const auto& link : l.links) {
                bytes += sizeof(LinkArea) + link.target.size();
            }
            if (bytes > (budget - budget / 4) - retained) {
                return;
            }
        }
        if (bytes <= (budget - budget / 4) - retained &&
            entries.emplace(index, MeasuredParagraph{rows, bytes}).second) {
            retained += bytes;
        }
    }
};
} // namespace

// Labels and table cells can originate outside the body shaper. Preserve
// their measured width and column alignment when using an embedded face.
static void embed_labels(Layout& layout) {
    if (layout.fonts.empty()) {
        return;
    }
    auto select = [&](Run& run, Face base) {
        if (run.font >= 0 || run.scale != 0 || run.content.empty()) {
            return;
        }
        const auto face = run.face ? static_cast<Face>(run.face) : base;
        if (face < Face::mono || face > Face::boldItalic) {
            return;
        }
        int64_t width = 0;
        for (unsigned char c : run.content) {
            if (c < 32 || c > 126) {
                return;
            }
            width += face == Face::mono ? 600 : advance(face, static_cast<char>(c));
        }
        if (width <= 0 || width > 1000000) {
            return;
        }
        for (int style : {int(face), 0}) {
            for (size_t i = 0; i < layout.fonts.size(); ++i) {
                auto& font = layout.fonts[i];
                if (font.style != style) {
                    continue;
                }
                int64_t natural = 0;
                for (unsigned char c : run.content) {
                    const auto* g = cjk::lookup_glyph(font, c);
                    if (!g) {
                        natural = 0;
                        break;
                    }
                    natural += g->advance;
                }
                if (natural > 0) {
                    run.font = static_cast<int>(i);
                    run.advance = static_cast<int>(width);
                    return;
                }
            }
        }
    };
    for (auto& page : layout.pages) {
        for (auto& line : page) {
            if (line.runs.empty() && !line.text.empty() && !line.drawWidth) {
                Run run{0, 0, line.text};
                select(run, line.face);
                if (run.font >= 0) {
                    line.runs.push_back(std::move(run));
                }
            } else {
                for (auto& run : line.runs) {
                    select(run, line.face);
                }
            }
        }
    }
}

// A return link must not silently move to a later citation when a page is
// opened in isolation. Distinguish local (@bib:) from remote (@@bib:)
// destinations in the page record. Compressed ranges may hide a number
// entirely, in which case the measured marker stays plain text.
static void bind_reference_returns(Layout& result) {
    std::map<std::string, size_t, std::less<>> first;
    for (size_t page = 0; page < result.pages.size(); ++page) {
        for (auto& line : result.pages[page]) {
            for (auto it = line.links.begin(); it != line.links.end();) {
                if (it->target.starts_with("bib:")) {
                    first.try_emplace(it->target, page);
                } else if (it->target.starts_with("@bib:")) {
                    const auto call = first.find(std::string_view(it->target).substr(1));
                    if (call == first.end()) {
                        it = line.links.erase(it);
                        continue;
                    }
                    if (call->second != page) {
                        it->target.insert(0, 1, '@');
                    }
                }
                ++it;
            }
        }
    }
}

// Measure only the first use of each note, at its actual column width.
static void attach_footnotes(std::vector<Box>& rows,
                             std::map<std::string, const Block*>& notes,
                             const Document& doc,
                             const PageGeometry& page,
                             int width) {
    if (notes.empty()) {
        return;
    }
    std::vector<Box> expanded;
    size_t copied = 0;
    for (size_t index = 0; index < rows.size(); ++index) {
        auto& row = rows[index];
        std::vector<Box> continuation;
        std::vector<LinkArea> areas = row.line.links;
        for (const auto& child : row.children) {
            areas.insert(areas.end(), child.links.begin(), child.links.end());
        }
        for (const auto& area : areas) {
            auto found = notes.find(area.target);
            if (found == notes.end()) {
                continue;
            }
            Block note = *found->second;
            notes.erase(found);
            note.appearance = note.appearance.resolved(page.profile.target);
            const auto size =
                note.appearance.size ? note.appearance.size : std::max(6, page.profile.size - 2);
            note.appearance.size = size;
            note.appearance.balance = 0;
            add_return_link(note);
            auto lines = wrap(note, width, size, doc.fonts);
            if (lines.empty()) {
                throw std::runtime_error("empty footnote");
            }
            lines.front().line.anchor = area.target;
            // Keep short notes atomic. For longer notes, expose measured line
            // boundaries to the same fitter that accounts for floats and keeps.
            int64_t total = size;
            for (const auto& line : lines) {
                total += line.height;
            }
            // After a split, later notes on the same callout line must follow
            // every continuation, including their opening lines. A queued
            // opening already reserves its separator gap in noteHeight.
            const bool queued =
                !continuation.empty() ||
                (row.noteHeight && total + row.noteHeight + row.height > page.available_height);
            const int occupied = queued ? 0 : row.noteHeight + row.height;
            const bool split =
                total > page.available_height / 3 || total + occupied > page.available_height;
            if (queued) {
                continuation.emplace_back();
            }
            auto& opening = queued ? continuation.back() : row;
            opening.noteHeight += size;
            const size_t count = split ? 1 : lines.size();
            for (size_t i = 0; i < count; ++i) {
                const auto& part = lines[i];
                if (opening.noteHeight + part.height + opening.height > page.available_height) {
                    throw std::runtime_error("footnote opening and reference exceed column height");
                }
                part.place(opening.notes, 0, opening.noteHeight);
                opening.noteHeight += part.height;
            }
            if (split && lines.size() > 2 && queued) {
                opening.avoidAfter = true;
            }
            for (size_t i = count; i < lines.size(); ++i) {
                const auto& part = lines[i];
                if (size + part.height > page.available_height) {
                    throw std::runtime_error("footnote line exceeds column height");
                }
                Box fragment{};
                fragment.continuationGap = size;
                fragment.noteHeight = part.height;
                fragment.avoidAfter = i + 2 == lines.size() && lines.size() > 3;
                part.place(fragment.notes, 0, 0);
                continuation.push_back(std::move(fragment));
            }
        }
        if (!continuation.empty()) {
            continuation.back().after = row.after;
            row.after = 0;
            continuation.back().avoidAfter = row.avoidAfter;
            row.avoidAfter = continuation.front().continuationGap && continuation.size() > 1;
            while (copied <= index) {
                expanded.push_back(std::move(rows[copied++]));
            }
            for (auto& part : continuation) {
                expanded.push_back(std::move(part));
            }
        }
    }
    if (copied) {
        while (copied < rows.size()) {
            expanded.push_back(std::move(rows[copied++]));
        }
        rows = std::move(expanded);
    }
}

// Append margin labels after column balancing. Neither the measurements nor
// the order of the original lines changes, including on cached reflows.
static void add_line_numbers(Layout& layout, const PageGeometry& page, int mode) {
    if (page.profile.columns > 2) {
        throw std::runtime_error("line numbers require one or two columns");
    }
    size_t number = 0;
    for (size_t i = 0; i < layout.pages.size(); ++i) {
        if (mode == 1) {
            number = 0;
        }
        auto& lines = layout.pages[i];
        const int left = page.left(i + 1);
        const int right = left + page.content_width;
        const auto count = lines.size();
        for (size_t j = 0; j < count; ++j) {
            const auto& row = lines[j];
            if (!row.numberedBodyLine) {
                continue;
            }
            const bool second =
                page.profile.columns == 2 && row.x >= left + page.column_width + page.column_gap;
            auto digits = std::to_string(++number);
            const int width = 4 * static_cast<int>(digits.size());
            const int x = second ? right + 4 : left - 4 - width;
            if (x < 0 || x + width > page.profile.target.width) {
                throw std::runtime_error("increase page margins for line numbers");
            }
            Line label{x, row.y, 6, std::move(digits), Face::mono};
            label.color = 0x666666;
            lines.push_back(std::move(label));
        }
    }
}

static Layout compose_article(const Document& doc, Profile profile, Measurements* cache) {
    // A paper has one title. Its resolved settings govern the entire page sequence.
    const auto title = doc.article && !doc.blocks.empty()
                           ? doc.blocks.front().appearance.resolved(profile.target)
                           : Appearance{};
    const PageGeometry page(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
    Layout result{profile.target, {{}}, doc.fonts};
    result.media = profile.media;
    if (doc.article) {
        auto& paper = result.paper;
        for (const auto& block : doc.blocks) {
            if (block.level == 1) {
                paper.title = block.text;
            } else if (block.role == Role::author) {
                paper.authors.push_back(block.text);
            } else if (block.role == Role::abstract || block.role == Role::keywords) {
                auto& field = block.role == Role::abstract ? paper.summary : paper.keywords;
                auto value = std::string_view(block.text);
                for (auto prefix : {"Abstract.  ",
                                    "Abstract  ",
                                    "Abstract—",
                                    "Keywords: ",
                                    "Keywords  ",
                                    "Index Terms—",
                                    "\xe6\x91\x98\xe8\xa6\x81\xef\xbc\x9a",
                                    "\xe5\x85\xb3\xe9\x94\xae\xe8\xaf\x8d\xef\xbc\x9a"}) {
                    if (value.starts_with(prefix)) {
                        value.remove_prefix(std::string_view(prefix).size());
                        break;
                    }
                }
                if (!field.empty()) {
                    field += "; ";
                }
                field += value;
            }
        }
    }
    int top = profile.margin;
    int after = 0;
    int body_gap = profile.size;
    flow::VBox body;
    auto wide_profile = profile;
    wide_profile.columns = 1;
    const PageGeometry wide(wide_profile, 0);
    bool spanning = false;
    // Spanning transitions can reuse the gap above an existing footer.
    flow::PageFooter footer{page.bottom, {}};
    // Close and balance the preceding columns before changing the available
    // width. Consecutive spanning captions and figures stay in the same flow.
    auto flush = [&] {
        if (!body.size()) {
            return;
        }
        const auto& geometry = spanning ? wide : page;
        body.resolve_groups(geometry.available_height);
        if (body.page_start(0) && !result.pages.back().empty()) {
            footer = {page.bottom, {}};
            result.pages.emplace_back();
            top = profile.margin;
            body_gap = after = 0;
        }
        int gap = std::max(body_gap, after);
        if (top == profile.margin && body.fit(0, geometry.available_height - gap, false) == 0) {
            gap = 0;
        }
        top = paginate(
            body, geometry, result, top + gap, footer, cache ? &cache->pagination : nullptr);
        body = flow::VBox{};
        after = 0;
        body_gap = profile.size;
    };
    std::map<std::string, const Block*> notes;
    for (const auto& b : doc.blocks) {
        if (b.role == Role::footnote) {
            notes.emplace(b.component.anchor, &b);
        }
    }
    size_t caption = 0;
    std::string_view caption_command;
    size_t deferred_panel_caption = doc.blocks.size();
    int previous_break = 0;
    for (size_t index = 0; index < doc.blocks.size(); ++index) {
        Block scratch{};
        const Block& resolved = resolve_style(doc.blocks[index], profile.target, scratch);
        Block listed = resolved;
        if (title.paper == 1 && listed.text.starts_with("- ")) {
            listed.text.replace(0, 1, "•");
        }
        const Block& block = listed;
        if (block.role == Role::footnote || block.component.anchor.starts_with("run:")) {
            continue;
        }
        if (block.component.style == NodeStyle::heading && index + 1 < doc.blocks.size() &&
            doc.blocks[index + 1].component.panelCount &&
            block.component.command == doc.blocks[index + 1].component.command) {
            deferred_panel_caption = index;
            caption = body.size();
            caption_command = block.component.command;
            continue;
        }
        // Carry forced breaks to the next visible block. A trailing request
        // creates no page, and a page request subsumes a column request.
        // At a shared boundary, page outranks column, then avoid and auto.
        const auto& style = block.appearance;
        const int boundary = std::max({previous_break, style.breakBefore, style.groupBefore});
        const int after_policy = std::max(style.breakAfter, style.groupAfter);
        previous_break = std::max(0, after_policy - 1);
        if (block.role == Role::author && !body.size() && !boundary && !previous_break) {
            const auto end = author_row(doc, index, page, result, top, after, footer, notes);
            if (end != index) {
                index = end - 1;
                continue;
            }
        }
        bool front =
            block.level == 1 || (block.role > Role::normal && block.role < Role::reference);
        if (block.role == Role::abstract || block.role == Role::keywords) {
            if (block.appearance.columnSpan == 1) {
                front = false;
            }
            // Never reorder a full-width keyword line ahead of an in-column abstract.
            if (body.size()) {
                front = false;
            }
        }
        bool full_width = !front && profile.columns > 1 && block.appearance.columnSpan == 2;
        // A heading immediately introducing a wide object belongs with it.
        // Measure it at that width before balancing the preceding columns.
        if (!front && profile.columns > 1 && !block.appearance.columnSpan &&
            (block.level || block.component.style == NodeStyle::heading) &&
            index + 1 < doc.blocks.size()) {
            const auto& next = doc.blocks[index + 1].appearance;
            full_width = (next.rules.empty() ? next.columnSpan
                                             : next.resolved(profile.target).columnSpan) == 2;
        }
        if (full_width != spanning) {
            flush();
            spanning = full_width;
        }
        if (!front) {
            body.request_break(boundary);
        } else if (boundary && !result.pages.back().empty()) {
            result.pages.emplace_back();
            top = profile.margin;
            after = 0;
        }
        const size_t group_start = !caption_command.empty() &&
                                           caption_command == block.component.command &&
                                           caption < body.size()
                                       ? caption
                                       : body.size();
        caption_command = {};
        if (block.component.style == NodeStyle::heading) {
            caption = body.size();
            caption_command = doc.blocks[index].component.command;
        }
        // Composite renderers consume several source blocks at once. The
        // environment boundary lives on the last one, even after packing.
        auto finish_group = [&](size_t last) {
            Block tail_scratch{};
            const auto& tail =
                resolve_style(doc.blocks[last], profile.target, tail_scratch).appearance;
            const int policy = std::max({after_policy, tail.breakAfter, tail.groupAfter});
            previous_break = std::max(0, policy - 1);
            body.group_breaks(group_start, style.groupKeep != 0, tail.groupKeep == 2, policy == 1);
            index = last;
        };
        const int track_width = spanning ? page.content_width : page.column_width;
        if (block.component.style == NodeStyle::aligned) {
            auto end = index + 1;
            while (end < doc.blocks.size() &&
                   doc.blocks[end].component.style == NodeStyle::aligned &&
                   !doc.blocks[end].component.indent) {
                ++end;
            }
            aligned_boxes(body, doc.blocks, index, end, track_width, page.profile.size);
            finish_group(end - 1);
            continue;
        }
        if (block.role == Role::tableHead && block.component.command.empty()) {
            const int base = style.size ? style.size + 1 : page.profile.size;
            const int left = left_inset(style, track_width);
            const int inner = content_width(style, track_width);
            std::vector<Box> table;
            table.push_back(
                grid_row(block, inner, base, false, doc.fonts, block.component.grid, &style));
            size_t end = index + 1;
            while (end < doc.blocks.size() && doc.blocks[end].role == Role::tableRow &&
                   doc.blocks[end].component.command.empty()) {
                Block row_scratch{};
                const auto& row_block = resolve_style(doc.blocks[end++], profile.target, row_scratch);
                // Pipe rows do not store the table's own padding. Keep an
                // explicit row value, and otherwise use the table style.
                Appearance look = row_block.appearance;
                if (look.tableRowPadding < 0) {
                    look.tableRowPadding = style.tableRowPadding;
                }
                if (look.color < 0) {
                    look.color = style.color;
                }
                if (look.background < 0) {
                    look.background = style.background;
                }
                if (!look.decoration) {
                    look.decoration = style.decoration;
                }
                if (!look.letterSpacing) {
                    look.letterSpacing = style.letterSpacing;
                }
                table.push_back(
                    grid_row(row_block, inner, base, false, doc.fonts, block.component.grid, &look));
            }
            for (size_t i = 0; i < table.size(); ++i) {
                Block row_scratch{};
                const auto& row_block =
                    resolve_style(doc.blocks[index + i], profile.target, row_scratch);
                Appearance look = row_block.appearance;
                if (i > 0) {
                    if (look.tableRowPadding < 0) {
                        look.tableRowPadding = style.tableRowPadding;
                    }
                    if (look.color < 0) {
                        look.color = style.color;
                    }
                    if (look.background < 0) {
                        look.background = style.background;
                    }
                    if (!look.decoration) {
                        look.decoration = style.decoration;
                    }
                    if (!look.letterSpacing) {
                        look.letterSpacing = style.letterSpacing;
                    }
                }
                shift_box(table[i], left);
                decorate_box(table[i], look, track_width);
            }
            apply_block_spacing(table, style);
            if (table.size() == 1) {
                body.append(std::move(table.front()));
            } else {
                body.append_table(std::move(table), std::max(6, base - 1), page.available_height);
            }
            body.float_group(group_start, style.floating, page.available_height);
            finish_group(end - 1);
            continue;
        }
        if (block.role == Role::tableHead && !block.component.command.empty()) {
            size_t end = index + 1;
            while (end < doc.blocks.size() && doc.blocks[end].role == Role::tableRow &&
                   doc.blocks[end].component.command == block.component.command) {
                ++end;
            }
            const int left = left_inset(style, track_width);
            auto table = advanced_grid(doc.blocks,
                                       index,
                                       end,
                                       content_width(style, track_width),
                                       page.profile.size,
                                       page.available_height,
                                       doc.fonts,
                                       page.profile.target);
            for (auto& row : table) {
                shift_box(row, left);
                decorate_box(row, style, track_width);
            }
            apply_block_spacing(table, style);
            if (!block.component.anchor.empty()) {
                auto& children = table.front().children;
                auto ink = std::ranges::find_if(children, ink_line);
                (ink == children.end() ? children.front() : *ink).anchor = block.component.anchor;
            }
            const int caption_size = std::max(6, page.profile.size - 2);
            std::vector<Box> caption;
            if (!block.component.continuation().empty()) {
                Block label{};
                label.text = block.component.continuation();
                label.component.style = NodeStyle::emphasis;
                caption = wrap(label, track_width, caption_size, doc.fonts);
            }
            body.append_table(std::move(table), caption_size, page.available_height, caption);
            body.float_group(group_start, block.appearance.floating, page.available_height);
            finish_group(end - 1);
            continue;
        }
        if (block.component.panelCount) {
            const size_t panel_start = body.size();
            auto rows = panel_rows(doc,
                                   index,
                                   track_width,
                                   page.profile.size,
                                   page.available_height,
                                   page.profile.target,
                                   block,
                                   0);
            for (auto& row : rows) {
                body.append(std::move(row));
            }
            if (deferred_panel_caption < doc.blocks.size()) {
                Block caption_scratch{};
                const Block& caption_block =
                    resolve_style(doc.blocks[deferred_panel_caption], profile.target, caption_scratch);
                auto caption_rows = block_boxes(caption_block,
                                                track_width,
                                                page.profile.size,
                                                page.available_height,
                                                true,
                                                doc.fonts);
                if (!caption_rows.empty() && !caption_block.component.anchor.empty()) {
                    auto& first = caption_rows.front();
                    auto& item = first.children.empty() ? first.line : first.children.front();
                    item.anchor = caption_block.component.anchor;
                }
                for (auto& row : caption_rows) {
                    body.append(std::move(row));
                }
                deferred_panel_caption = doc.blocks.size();
            }
            body.float_group(panel_start, block.appearance.floating, page.available_height);
            finish_group(index + block.component.panelCount - 1);
            continue;
        }
        auto measure = [&] {
            const bool memoize = cache && cache->budget && is_paragraph(block);
            if (memoize) {
                if (auto hit = cache->entries.find(index); hit != cache->entries.end()) {
                    ++cache->reused;
                    return hit->second.lines;
                }
            }
            auto rows = block_boxes(block,
                                    front ? page.content_width : track_width,
                                    page.profile.size,
                                    page.available_height,
                                    index + 1 == doc.blocks.size() ||
                                        doc.blocks[index + 1].role != Role::tableRow,
                                    doc.fonts);
            if (memoize) {
                cache->remember(index, rows);
            }
            return rows;
        };
        auto rows = measure();
        if (is_paragraph(block) || block.role == Role::author) {
            if (title.lineNumbers && is_paragraph(block) &&
                (block.formulas.empty() || !block.formulas.front().display)) {
                for (auto& row : rows) {
                    auto& line = row.children.empty() ? row.line : row.children.front();
                    line.numberedBodyLine = true;
                }
            }
            attach_footnotes(rows, notes, doc, page, track_width);
        }
        if (doc.article && block.level >= 2 && !rows.empty()) {
            auto& first = rows.front();
            auto& line = first.children.empty() ? first.line : first.children.front();
            line.headingLevel = block.level - 1;
            line.headingText = block.text;
            line.headingSource = index;
        }
        if (!block.component.anchor.empty()) {
            if (rows.empty()) {
                throw std::runtime_error("empty anchor destination");
            }
            auto& first = rows.front();
            auto& item = first.children.empty() ? first.line : first.children.front();
            item.anchor = block.component.anchor;
        }
        if (!front) {
            if (!rows.empty()) {
                const bool keep_inside =
                    block.appearance.breakInside &&
                    (!is_paragraph(block) || flow::fits_fresh_column(rows, page.available_height));
                if (keep_inside) {
                    for (size_t r = 1; r < rows.size(); ++r) {
                        rows[r - 1].avoidAfter = true;
                    }
                }
                if (after_policy == 1) {
                    rows.back().avoidAfter = true;
                }
            }
            if (!body.size() && !rows.empty() && block.appearance.marginTop >= 0) {
                body_gap = block.appearance.marginTop;
            }
            for (auto& row : rows) {
                body.append(std::move(row));
            }
            if (block.role == Role::figure || block.component.style == NodeStyle::drawing) {
                body.float_group(group_start, block.appearance.floating, page.available_height);
            }
            if (style.groupKeep) {
                body.group_breaks(group_start, true, style.groupKeep == 2, false);
            }
            continue;
        }
        place_front_matter(rows, page, result, top, after, footer);
    }
    flush();
    if (!notes.empty()) {
        throw std::runtime_error("unplaced footnote");
    }
    if (title.lineNumbers) {
        add_line_numbers(result, page, title.lineNumbers);
    }
    add_running_heads(result, doc, page, title.runningHead);
    if (!title.folio) {
        add_page_numbers(result, profile);
    }
    bind_reference_returns(result);
    embed_labels(result);
    return result;
}

Layout typeset(const Document& doc, Profile profile) {
    return compose_article(doc, profile, nullptr);
}

struct ArticleSession::Impl {
    Document article;
    Measurements cache;
};

ArticleSession::ArticleSession(Document article, size_t budget) : impl(std::make_unique<Impl>()) {
    validate(article);
    if (!article.article) {
        throw std::invalid_argument("expected compiled article");
    }
    impl->article = std::move(article);
    impl->cache.budget = budget;
}

ArticleSession::~ArticleSession() = default;
ArticleSession::ArticleSession(ArticleSession&&) noexcept = default;
ArticleSession& ArticleSession::operator=(ArticleSession&&) noexcept = default;

const Document& ArticleSession::document() const {
    return impl->article;
}

void ArticleSession::replace_paragraph(size_t index, Block paragraph) {
    auto& block = impl->article.blocks.at(index);
    if (!is_paragraph(block) || !is_paragraph(paragraph) ||
        block.component.anchor != paragraph.component.anchor) {
        throw std::invalid_argument("expected a paragraph with unchanged anchor");
    }
    std::swap(block, paragraph);
    try {
        validate(impl->article);
    } catch (...) {
        std::swap(block, paragraph);
        throw;
    }
    impl->cache.erase(index);
}

Layout ArticleSession::reflow(Target target) {
    auto& cache = impl->cache;
    const auto profile = resolve(impl->article, target);
    if (cache.target != target) {
        cache.entries.clear();
        cache.pagination.sections.clear();
        cache.retained = 0;
        cache.target = target;
    }
    cache.reused = 0;
    cache.pagination.begin(cache.budget / 4);
    auto result = compose_article(impl->article, profile, &cache);
    auto& plans = cache.pagination.sections;
    plans.erase(plans.lower_bound(cache.pagination.next), plans.end());
    return result;
}

size_t ArticleSession::reused_page_plans() const {
    return impl->cache.pagination.reused;
}

size_t ArticleSession::computed_page_plans() const {
    return impl->cache.pagination.computed;
}

size_t ArticleSession::reused_paragraphs() const {
    return impl->cache.reused;
}
} // namespace typiset
