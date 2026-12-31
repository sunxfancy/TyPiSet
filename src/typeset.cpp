#include "paragraph_tail.hpp"
#include "footnote_calls.hpp"
#include "pipe_row.hpp"
#include <typiset/article_session.hpp>
#include <map>
#include <list>
#include <deque>
#include "boxes.hpp"
#include "flow_internal.hpp"
#include "pagination_memo.hpp"
#include "line_break.hpp"
#include "hyphen.hpp"
#include "shaping.hpp"
#include "grapheme.hpp"
extern "C" {
#include <SheenBidi.h>
}
#include <numeric>
#include <ranges>
#include "drawing.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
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

// Helvetica WinAnsi advances, thousandths of an em.
constexpr int sans_widths[95] = {
    278, 278, 355, 556, 556, 889, 667, 191, 333, 333, 389, 584, 278, 333, 278, 278, 556, 556, 556,
    556, 556, 556, 556, 556, 556, 556, 278, 278, 584, 584, 584, 556, 1015, 667, 667, 722, 722, 667,
    611, 778, 722, 278, 500, 667, 556, 833, 722, 778, 667, 778, 722, 667, 611, 722, 667, 944, 667,
    667, 611, 278, 278, 278, 469, 556, 333, 556, 556, 500, 556, 556, 278, 556, 556, 222, 222, 500,
    222, 833, 556, 556, 556, 556, 333, 500, 278, 556, 500, 722, 500, 500, 500, 334, 260, 334, 584};

bool framed_listing_unicode(std::string_view text) {
    for (size_t pos = 0; pos < text.size();) {
        if (next_utf8(text, pos) > 127) {
            return true;
        }
    }
    return false;
}

int advance(Face face, char c) {
    if (face == Face::mono) {
        return 600;
    }
    if (face == Face::sans) {
        return sans_widths[c - 32];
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

// A specified baseline already reserves space for ordinary descenders.
// Only add external clearance when the formula exceeds the text box.
static void fit_inline_math(int& up, int& down, int size, int leading,
                            const Formula& formula, double scale, bool compact) {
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

#include "unicode_wrap.hpp"

thread_local bool body_mono = false;

int extra_of(const Appearance& style, int property, int fallback = 0) {
    int value = fallback;
    for (const auto& rule : style.rules) {
        if (static_cast<int>(rule.declaration.property) == property) {
            value = rule.declaration.value;
        }
    }
    return value;
}

std::vector<Box> wrap(
    const Block& b, int width, int base, const Fonts& fonts, bool bold = false, bool cell = false) {
    const int ligatures = extra_of(b.appearance, 58, 0);
    engine::set_shape_options(ligatures == 1, engine::locale_tag(extra_of(b.appearance, 59, 1)));
    const int track = b.appearance.letterSpacing ? b.appearance.letterSpacing / 100 : extra_of(b.appearance, 56, 0);
    const bool micro = extra_of(b.appearance, 79, 0) != 0;
    const int protrude = extra_of(b.appearance, 54, micro ? 350 : 0);
    const int expand = extra_of(b.appearance, 55, micro ? 20 : 0);
    const int kern = extra_of(b.appearance, 57, micro ? 1 : 0);
    const int spacing = b.appearance.wordSpacing ? b.appearance.wordSpacing / 100 : (micro ? 40 : 0);
    const bool liga = ligatures == 2;
    const bool loose = ligatures == 1;
    const int fontset = extra_of(b.appearance, 73, 0);
    const bool centered = b.appearance.alignment == 2 ||
                          (!b.appearance.alignment &&
                           (b.level == 1 || b.role == Role::author || b.role == Role::affiliation));
    const bool ref = b.role == Role::reference;
    const auto face = fontset == 5 ? Face::sans
                      : b.appearance.face ? Face(b.appearance.face)
                      : fontset == 2     ? Face::bold
                      : fontset == 3     ? Face::italic
                      : fontset == 4 || b.appearance.fontFamily == 2 ? Face::mono
                      : (bold || b.level || b.component.style == NodeStyle::heading) ? Face::bold
                      : (b.component.style == NodeStyle::emphasis || b.role == Role::affiliation ||
                         b.role == Role::keywords)
                          ? Face::italic
                          : (body_mono || fontset == 4 ? Face::mono : Face::roman);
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
        auto f = b.formulas.front();
        const bool multline = f.tex.find("\\begin{multline}") != std::string::npos;
        auto label = f.number ? "(" + std::to_string(f.number) + ")" : "";
        int label_width = 0;
        for (char c : label) {
            label_width += advance(face, c) * size;
        }
        label_width = (label_width + 999) / 1000;
        int available = width - (label.empty() ? 0 : label_width + size);
        if (available <= 0) {
            throw flow::FrameFitError("no room for equation number");
        }
        if (multline) {
            f = render_math(f.tex, true, available, size).formula;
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
            const double centered =
                std::min((width - scale * span) / 2., double(available - scale * span));
            double left = multline ? 0. : centered;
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
            // Explicit outer padding is applied by apply_block_spacing.
            // Preserve the default clearance at internal line breaks.
            const int top = i == 1 && b.appearance.paddingTop >= 0 ? 0 : size / 4;
            const int bottom = i + 1 == cuts.size() && b.appearance.paddingBottom >= 0
                                   ? 0
                                   : size / 4;
            const int rise = std::max(size, up) + top;
            rows.push_back({std::move(line),
                            rise + std::max(down, size / 4) + bottom,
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
    const ParagraphTail tail{extra_of(b.appearance, engine::minLastLine, -1),
                             b.appearance.balance == 2};
    if ((b.appearance.balance || tail.minimum > 0) && !b.appearance.whiteSpace) {
        const int indent =
            centered ? 0 : std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        size_t formula = 0;
        breaks = balanced_breaks(
            text,
            (width - indent) * 1000,
            (width - hanging) * 1000,
            advance(face, ' ') * size + b.appearance.wordSpacing,
            [&](size_t i) {
                return text[i] == 1 ? size * b.formulas.at(formula++).width
                                    : size * advance(at(i), text[i]);
            },
            tail.pretty,
            b.appearance.hyphens,
            [&](size_t begin, int used) {
                return (tail.pretty || tail.minimum > 0) &&
                       tail.too_short(std::string_view(text).substr(begin), used,
                                      (width - hanging) * 1000);
            });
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
        const int space_extra = size * spacing / 10;
        const Glue glue{advance(face, ' ') * size + space_extra, size * 350, size * 60};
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
            auto glyph_advance = [&](size_t pos) {
                int adv = size * advance(at(pos), text[pos]);
                if (expand > 0) {
                    adv = adv * (1000 + expand) / 1000;
                }
                if (liga && pos + 1 < text.size() && text[pos] == 'f' &&
                    (text[pos + 1] == 'i' || text[pos + 1] == 'l')) {
                    adv = adv * 85 / 100;
                }
                if (kern && pos > 0) {
                    const char a = text[pos - 1], d = text[pos];
                    if ((a == 'f' && d == 'f') || (a == 'A' && (d == 'V' || d == 'W' || d == 'Y')) ||
                        (a == 'T' && (d == 'o' || d == 'e' || d == 'a')) || (a == 'V' && d == 'a') ||
                        (a == 'W' && d == 'A')) {
                        adv -= size * 40;
                    }
                }
                if (track && pos + 1 < planned) {
                    adv += size * track;
                }
                return std::max(0, adv);
            };
            Atom atom{c == 1     ? std::min(limit, size * b.formulas.at(probe++).width)
                      : c == ' ' ? glue.natural
                                 : glyph_advance(end),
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
            throw flow::FrameFitError("article column too narrow");
        }
        if (end < planned) {
            breaks.clear();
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
        const double bound = expand > 0 ? expand / 1000.0 : 0;
        auto glyph = [&](char c, size_t pos) {
            int adv = size * advance(at(pos), c);
            if (expand > 0) {
                adv = adv * (1000 + expand) / 1000;
            }
            if (liga && pos + 1 < text.size() && c == 'f' &&
                (text[pos + 1] == 'i' || text[pos + 1] == 'l')) {
                adv = adv * 85 / 100;
            }
            if (kern && pos > 0) {
                const char a = text[pos - 1];
                if ((a == 'f' && c == 'f') || (a == 'A' && (c == 'V' || c == 'W' || c == 'Y')) ||
                    (a == 'T' && (c == 'o' || c == 'e' || c == 'a')) || (a == 'V' && c == 'a') ||
                    (a == 'W' && c == 'A')) {
                    adv -= size * 40;
                }
            }
            return std::max(0, adv);
        };
        for (char c : s) {
            used += c == 1 ? std::min(limit, size * b.formulas.at(probe++).width) : glyph(c, cursor);
            if (c != ' ' && track && cursor + 1 < offset + s.size()) {
                used += size * track;
            }
            ++cursor;
        }
        if (protrude > 0 && !s.empty()) {
            used += size * protrude / 10;
        }
        double scale = 1;
        if (bound > 0 && used > 0) {
            if (used > limit && track == 0) {
                scale = std::max(1.0 - bound, double(limit) / used);
            } else if (justify_text(b, centered, ref) && start < text.size() && used < limit) {
                scale = std::min(1.0 + bound, double(limit) / used);
            }
        }
        used = int(std::lround(used * scale));
        auto spaces = std::count(s.begin(), s.end(), ' ');
        double extra = 0;
        if (justify_text(b, centered, ref) && start < text.size() && spaces) {
            extra = b.appearance.alignment == 4
                        ? double(limit - used) / (1000. * double(spaces))
                        : glue.adjustment(limit - used, static_cast<int>(spaces));
            if (expand > 0) {
                const double cap = size * (bound + 0.35);
                extra = std::clamp(extra, -cap, cap);
            }
        }
        extra += b.appearance.wordSpacing / 1000.;
        if (centered) {
            inset += (limit - used) / 2000;
        } else if (b.appearance.alignment == 3) {
            inset += std::max(0, (limit - used) / 1000);
        }
        const bool short_line = start == text.size() && !rows.empty() &&
            tail.too_short(s, used * scale + spaces * b.appearance.wordSpacing, limit);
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
                         : advance(at(offset + i), s[i]) * size / 1000. * scale +
                               (s[i] == ' ' ? extra + spacing / 10.0 : 0) +
                               (track && s[i] != ' ' && i + 1 < s.size() ? size * track / 1000. : 0);
                if (offset + i >= size_t(link.start)) {
                    areas.back().right = x;
                }
                if (offset + i + 1 == size_t(link.end)) {
                    ++index;
                }
            }
        }
        const int height = line_height(b.appearance, size, size + (size + 3) / 4, rows.size());
        if (insert || !faces.empty() || probe != formula_index || track || scale != 1 ||
            expand > 0 || protrude > 0 || kern || liga || loose || spacing > 0) {
            Line line{inset, 0, size, s, face, extra};
            line.links = std::move(areas);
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
                    fit_inline_math(up, down, size, b.appearance.lineHeight ? height : 0, f, scale,
                                engine::extra(b.appearance, engine::compactMath, 0));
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
                        x += advance(current, s[i]) * size / 1000. * scale +
                             (s[i] == ' ' ? extra : 0) +
                             (track && s[i] != ' ' && i + 1 < source_length ? size * track / 1000.
                                                                            : 0);
                        ++i;
                    }
                    if (track || scale != 1 || expand > 0 || protrude > 0 || kern || liga || loose ||
                        spacing > 0) {
                        double pen = origin;
                        for (size_t k = first; k < i; ++k) {
                            line.runs.push_back({pen, 0, std::string(1, s[k]), int(current)});
                            double adv = advance(current, s[k]) * size / 1000. * scale;
                            if (expand > 0) {
                                adv *= (1000.0 + expand) / 1000.0;
                            }
                            if (liga && k + 1 < s.size() && s[k] == 'f' &&
                                (s[k + 1] == 'i' || s[k + 1] == 'l')) {
                                adv *= 0.85;
                            }
                            if (loose && k + 1 < s.size() && s[k] == 'f' &&
                                (s[k + 1] == 'i' || s[k + 1] == 'l')) {
                                // Separate letters stay wider than a joined pair.
                                adv *= 1.18;
                            }
                            if (kern && k > first) {
                                const char a = s[k - 1], d = s[k];
                                if ((a == 'f' && d == 'f') ||
                                    (a == 'A' && (d == 'V' || d == 'W' || d == 'Y')) ||
                                    (a == 'T' && (d == 'o' || d == 'e' || d == 'a')) ||
                                    (a == 'V' && d == 'a') || (a == 'W' && d == 'A')) {
                                    adv -= size * 0.04;
                                }
                            }
                            if (protrude > 0 && k == first) {
                                const double hang =
                                    cjk::hang_amount(static_cast<unsigned char>(s[k]), adv,
                                                     protrude, true);
                                line.runs.back().offset -= hang;
                            }
                            pen += adv + (s[k] == ' ' ? extra + spacing / 10.0 : 0) +
                                   (track && s[k] != ' ' && k + 1 < i ? size * track / 1000. : 0);
                        }
                    } else {
                        line.runs.push_back({origin, 0, s.substr(first, i - first), int(current)});
                    }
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
            rows.back().sourceByte = offset;
            paint_inline_line(rows.back(), b, offset, s, size);
            (rows.back().children.empty() ? rows.back().line : rows.back().children.front())
                .lastLineTooShort = short_line;
            continue;
        }
        rows.push_back({{inset, 0, size, s, face, extra}, height, gap, b.level != 0});
        rows.back().sourceByte = offset;
        rows.back().line.links = std::move(areas);
        paint_inline_line(rows.back(), b, offset, s, size);
        (rows.back().children.empty() ? rows.back().line : rows.back().children.front())
            .lastLineTooShort = short_line;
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
        throw flow::FrameFitError("table columns too narrow for target");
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
    const int fill = (look.background >= 0 ? look.background : b.appearance.background);
    if (fill >= 0 && row.height > 0) {
        Line box{0, 0, size, "", Face::roman};
        box.color = fill;
        std::ostringstream paint;
        paint.imbue(std::locale::classic());
        paint << std::fixed << std::setprecision(3) << ((fill >> 16) & 255) / 255.0 << ' '
              << ((fill >> 8) & 255) / 255.0 << ' ' << (fill & 255) / 255.0 << " rg 0 " << -row.height
              << ' ' << width << ' ' << row.height << " re f";
        box.runs.push_back({0, 1, paint.str()});
        row.children.insert(row.children.begin(), std::move(box));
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
    auto rgb = [&](int color, const char* fallback) {
        if (color < 0) {
            return std::string(fallback);
        }
        std::ostringstream out;
        out.setf(std::ios::fixed);
        out.precision(3);
        out << ((color >> 16) & 255) / 255.0 << ' ' << ((color >> 8) & 255) / 255.0 << ' '
            << (color & 255) / 255.0 << ' ';
        return out.str();
    };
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
                throw flow::FrameFitError("drawing label too long for target: " + label);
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
                throw flow::FrameFitError("drawing label too long for target: " + label);
            }
            int dx = int(x * scale - units * size / 2000.);
            result.children.push_back(
                {left + dx, int(y * scale) + size / 3, size, label, Face::roman});
            continue;
        }
        if (op == "rgbfill" || op == "rgbline") {
            const auto& spec = label;
            const auto comma = spec.find(',');
            const auto comma2 = spec.find(',', comma + 1);
            const double r = std::stoi(spec.substr(0, comma)) / 255.;
            const double g = std::stoi(spec.substr(comma + 1, comma2 - comma - 1)) / 255.;
            const double bch = std::stoi(spec.substr(comma2 + 1)) / 255.;
            if (op == "rgbfill") {
                path << r << ' ' << g << ' ' << bch << " rg " << x << " " << -v << " " << u - x << " "
                     << v - y << " re f ";
            } else {
                path << r << ' ' << g << ' ' << bch << " RG 1.45 w " << x << " " << -y << " m " << u << " "
                     << -v << " l S ";
            }
            continue;
        }
        path << (op == "grid" ? "0.82 G 0.6 w "
                              : rgb(b.appearance.color, "0.09 0.24 0.36 ") + "RG 1.45 w ");
        if (op == "fill" || op == "box") {
            path << (op == "fill" ? rgb(b.appearance.color, "0.07 0.42 0.53 ") + "rg "
                                  : rgb(b.appearance.background, "0.93 0.97 0.98 ") + "rg ")
                 << x << " " << -v << " " << u - x << " " << v - y << " re "
                 << (op == "fill" ? "f " : "B ");
        } else if (op == "circle") {
            const double cx = (x + u) / 2.;
            const double cy = -(y + v) / 2.;
            const double radius = std::max(0.5, std::min(u - x, v - y) / 2.);
            path << (rgb(b.appearance.color, "0.07 0.42 0.53 ") + "rg ");
            constexpr int segments = 12;
            for (int i = 0; i <= segments; ++i) {
                const double t = 2 * 3.14159265358979323846 * i / segments;
                const double px = cx + radius * std::cos(t);
                const double py = cy - radius * std::sin(t);
                path << px << " " << py << (i ? " l " : " m ");
            }
            path << "h f ";
        } else if (op == "diamond") {
            int mx = (x + u) / 2;
            int my = -(y + v) / 2;
            path << rgb((b.appearance.background >= 0 ? b.appearance.background : b.appearance.color), "1 0.94 0.78 ") << "rg " << x
                 << " " << my << " m " << mx << " " << -y << " l " << u << " " << my << " l " << mx
                 << " " << -v << " l h B ";
        } else {
            path << x << " " << -y << " m " << u << " " << -v << " l S ";
            if (op == "arrow") {
                path << rgb(b.appearance.color, "0.09 0.24 0.36 ") << "rg " << u << " " << -v
                     << " m " << u - 4 << " " << 6 - v << " l " << u + 4 << " " << 6 - v
                     << " l h f ";
            }
        }
    }
    if (!b.image.rgb.empty() && drawing.hasFrame) {
        Line backdrop{};
        backdrop.image = b.image;
        backdrop.x = left + int(drawing.frameL * scale);
        backdrop.y = int(drawing.frameT * scale);
        backdrop.drawWidth = std::max(1, int((drawing.frameR - drawing.frameL) * scale));
        backdrop.drawHeight = std::max(1, int((drawing.frameB - drawing.frameT) * scale));
        result.children.insert(result.children.begin(), std::move(backdrop));
    }
    if (!b.image.rgb.empty() && drawing.hasFrame) {
        std::ostringstream frame;
        frame.imbue(std::locale::classic());
        // Inset corners use drawing units; the PDF cm matrix below applies scale once.
        frame << rgb(b.appearance.color, "0.09 0.24 0.36 ") << "RG 1.45 w " << drawing.frameL
              << " " << -drawing.frameT << " m " << drawing.frameR << " " << -drawing.frameT
              << " l " << drawing.frameR << " " << -drawing.frameB << " l " << drawing.frameL
              << " " << -drawing.frameB << " l " << drawing.frameL << " " << -drawing.frameT
              << " l S ";
        path << frame.str();
    }
    Line layer{left, 0, base, "", Face::roman};
    layer.runs.push_back({0, scale, path.str()});
    result.children.insert(result.children.begin() + (b.image.rgb.empty() ? 0 : 1), std::move(layer));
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

static double listing_run_width(const Line& line, const Run& run);
static double listing_line_width(const Line& line);

static bool framed_bar_run(const Run& run) {
    return run.scale == 0 && (run.content == "|" || run.content == " |");
}

static void isolate_framed_bar_run(Line& line) {
    if (line.runs.empty()) {
        return;
    }
    auto& last = line.runs.back();
    if (last.scale != 0 || framed_bar_run(last)) {
        return;
    }
    if (last.content.size() >= 2 && last.content.substr(last.content.size() - 2) == " |") {
        const int bar_units = advance(Face::mono, ' ') + advance(Face::mono, '|');
        last.content.resize(last.content.size() - 2);
        if (last.advance > 0) {
            last.advance = std::max(0, last.advance - bar_units);
        }
        Run bar{last.offset + listing_run_width(line, last), 0, " |", int(Face::mono)};
        bar.advance = bar_units;
        line.runs.push_back(std::move(bar));
        return;
    }
    if (last.content.size() >= 1 && last.content.back() == '|') {
        const int pipe_units = advance(Face::mono, '|');
        const bool with_space = last.content.size() >= 2 && last.content[last.content.size() - 2] == ' ';
        if (with_space && last.content.size() == 2) {
            Run bar{last.offset, 0, " |", int(Face::mono)};
            bar.advance = advance(Face::mono, ' ') + pipe_units;
            last.content.clear();
            last.advance = 0;
            line.runs.back() = std::move(bar);
            return;
        }
        if (last.content.back() == '|' && last.content.size() > 1) {
            const std::string tail = with_space ? " |" : "|";
            const int bar_units = with_space ? advance(Face::mono, ' ') + pipe_units : pipe_units;
            last.content.resize(last.content.size() - tail.size());
            if (last.advance > 0) {
                last.advance = std::max(0, last.advance - bar_units);
            }
            Run bar{last.offset + listing_run_width(line, last), 0, tail, int(Face::mono)};
            bar.advance = bar_units;
            line.runs.push_back(std::move(bar));
        }
    }
}

static double listing_run_width(const Line& line, const Run& run) {
    if (run.scale != 0) {
        return 0;
    }
    if (run.advance > 0) {
        return run.advance * line.size / 1000.0;
    }
    if (!run.content.empty()) {
        const Face face = run.face ? Face(run.face) : line.face;
        int units = 0;
        for (unsigned char c : run.content) {
            units += face == Face::mono ? 600 : advance(face, static_cast<char>(c));
        }
        return units * line.size / 1000.0;
    }
    return 0;
}

static double listing_line_width(const Line& line) {
    double end = 0;
    for (const auto& run : line.runs) {
        end = std::max(end, run.offset + listing_run_width(line, run));
    }
    if (line.runs.empty()) {
        for (unsigned char c : line.text) {
            end += advance(line.face, static_cast<char>(c)) * line.size / 1000.0;
        }
    }
    return end;
}

constexpr std::string_view kBibParaSep = "\xe2\x80\xa9";

std::vector<Box> wrap_bibliography_entry(Block reference, int width, int base, const Fonts& fonts) {
    auto year =
        std::ranges::find(reference.links, reference.component.anchor, &LinkSpan::target);
    if (year != reference.links.end()) {
        year->target.insert(0, 1, '@');
    } else {
        add_return_link(reference);
    }
    const auto sep = reference.text.find(kBibParaSep);
    if (sep == std::string::npos) {
        return wrap(reference, width, base, fonts);
    }
    std::vector<Box> rows;
    size_t start = 0;
    bool first = true;
    const int member_inset = base * 2;
    while (start <= reference.text.size()) {
        const auto pos = reference.text.find(kBibParaSep, start);
        const auto end = pos == std::string::npos ? reference.text.size() : pos;
        if (end > start) {
            Block part = reference;
            part.text = reference.text.substr(start, end - start);
            part.links.clear();
            for (const auto& link : reference.links) {
                if (link.end <= int(start) || link.start >= int(end)) {
                    continue;
                }
                part.links.push_back({std::max(0, link.start - int(start)),
                                      std::min(int(end - start), link.end - int(start)),
                                      link.target});
            }
            const bool member = !first;
            if (member) {
                part.appearance.firstIndent = 0;
                part.appearance.hangingIndent = 0;
            }
            auto part_rows =
                wrap(part, member ? std::max(1, width - member_inset) : width, base, fonts);
            if (member) {
                for (auto& row : part_rows) {
                    row.line.x += member_inset;
                }
            }
            if (!rows.empty() && !part_rows.empty()) {
                rows.back().gap = std::max(rows.back().gap, base / 3);
            }
            rows.insert(rows.end(),
                        std::make_move_iterator(part_rows.begin()),
                        std::make_move_iterator(part_rows.end()));
            first = false;
        }
        if (pos == std::string::npos) {
            break;
        }
        start = pos + kBibParaSep.size();
    }
    return rows;
}

std::vector<Box>
make_boxes(const Block& b, int width, int base, int capacity, bool last, const Fonts& fonts) {
    if (b.component.style == NodeStyle::code) {
        int inset = std::min(width / 3, b.appearance.inset);
        const bool framed_line = b.text.size() >= 4 && b.text[0] == '|' && b.text[1] == ' ' &&
                                 b.text[b.text.size() - 1] == '|' && b.text[b.text.size() - 2] == ' ';
        const bool frame_rule = b.text.size() >= 2 && b.text.front() == '+' && b.text.back() == '+';
        if (frame_rule) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            Line line{inset, 0, size, b.text, Face::mono};
            line.color = b.appearance.color;
            return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
        }
        if (framed_line) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            if (framed_listing_unicode(b.text)) {
                auto rows = unicode_wrap(
                    b, std::max(width - inset, int(b.text.size()) * size * 2), base, size,
                    Face::mono, false, false, fonts);
                for (auto& row : rows) {
                    row.line.x += inset;
                    isolate_framed_bar_run(row.line);
                }
                return rows;
            }
            const Face baseFace = Face::mono;
            if (b.appearance.spans.empty()) {
                Line line{inset, 0, size, b.text, baseFace};
                line.color = b.appearance.color;
                return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
            }
            std::vector<Face> faces(b.text.size(), baseFace);
            for (auto span : b.appearance.spans) {
                if (span.start >= 0 && span.end <= int(b.text.size()) && span.face >= 1 &&
                    span.face <= 4) {
                    std::fill(faces.begin() + span.start, faces.begin() + span.end, Face(span.face));
                }
            }
            auto width_of = [&](size_t from, size_t to) {
                int units = 0;
                for (size_t i = from; i < to; ++i) {
                    units += advance(faces[i], b.text[i]) * size;
                }
                return (units + 999) / 1000;
            };
            Line line{inset, 0, size, "", baseFace};
            double x = 0;
            for (size_t i = 0; i < b.text.size();) {
                size_t j = i + 1;
                while (j < b.text.size() && faces[j] == faces[i]) {
                    ++j;
                }
                line.runs.push_back({x, 0, b.text.substr(i, j - i), int(faces[i])});
                x += width_of(i, j);
                i = j;
            }
            line.color = b.appearance.color;
            isolate_framed_bar_run(line);
            return {{line, line_height(b.appearance, size, size + 3, 0), 0, false}};
        }
        if (non_ascii(b.text)) {
            int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
            auto rows = unicode_wrap(b, width - inset, base, size, Face::roman, false, false, fonts);
            for (auto& row : rows) {
                row.line.x += inset;
            }
            return rows;
        }
        int size = b.appearance.size ? b.appearance.size : std::max(7, base - 2);
        const Face baseFace = b.appearance.face == 1 ? Face::roman : Face::mono;
        if (b.appearance.spans.empty() && baseFace == Face::mono && !b.appearance.letterSpacing) {
            int chars = (width - inset) * 10 / (size * 6);
            if (chars < 1) {
                throw flow::FrameFitError("listing column too narrow");
            }
            std::vector<Box> rows;
            const auto separator = b.text.find("  ", b.text.find_first_not_of(' '));
            const int gutter = separator < 10 ? static_cast<int>(separator) + 2 : 4;
            for (size_t pos = 0; pos < b.text.size();) {
                int hanging = pos ? std::min(gutter, chars / 3) : 0;
                size_t length = std::min(b.text.size() - pos, size_t(chars - hanging));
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
                rows.push_back(
                    {{inset + hanging * size * 6 / 10, 0, size, std::move(fragment), Face::mono},
                     line_height(b.appearance, size, size + 3, rows.size()),
                     0,
                     false});
                rows.back().line.color = b.appearance.color;
            }
            return rows;
        }
        std::vector<Face> faces(b.text.size(), baseFace);
        for (auto span : b.appearance.spans) {
            if (span.start >= 0 && span.end <= int(b.text.size()) && span.face >= 1 && span.face <= 4) {
                std::fill(faces.begin() + span.start, faces.begin() + span.end, Face(span.face));
            }
        }
        auto width_of = [&](size_t from, size_t to) {
            int units = 0;
            for (size_t i = from; i < to; ++i) {
                units += advance(faces[i], b.text[i]) * size;
            }
            return (units + 999) / 1000;
        };
        std::vector<Box> rows;
        const auto separator = b.text.find("  ", b.text.find_first_not_of(' '));
        const int gutter = separator < 10 ? static_cast<int>(separator) + 2 : 4;
        for (size_t pos = 0; pos < b.text.size();) {
            size_t end = pos;
            int hanging = pos ? std::min(gutter, 8) : 0;
            while (end < b.text.size() && width_of(pos, end + 1) + hanging * size * 6 / 10 <= width - inset) {
                ++end;
            }
            if (end == pos) {
                ++end;
            }
            if (end < b.text.size() && b.text[end] != ' ') {
                auto space = b.text.rfind(' ', end);
                if (space != b.text.npos && space > pos) {
                    end = space + 1;
                }
            }
            auto fragment = b.text.substr(pos, end - pos);
            Line line{inset + hanging * size * 6 / 10, 0, size, fragment, baseFace};
            if (!b.appearance.spans.empty() || baseFace != Face::mono || b.appearance.letterSpacing) {
                double x = 0;
                size_t i = pos;
                while (i < end) {
                    size_t j = b.appearance.letterSpacing ? i + 1 : i + 1;
                    while (!b.appearance.letterSpacing && j < end && faces[j] == faces[i]) {
                        ++j;
                    }
                    Run run{x, 0, b.text.substr(i, j - i), int(faces[i])};
                    line.runs.push_back(std::move(run));
                    x += width_of(i, j);
                    if (b.appearance.letterSpacing && j < end) {
                        x += b.appearance.letterSpacing / 1000.;
                    }
                    i = j;
                }
                line.text.clear();
            }
            pos = end;
            rows.push_back({std::move(line), line_height(b.appearance, size, size + 3, rows.size()), 0, false});
            rows.back().line.color = b.appearance.color;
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
            const bool bibliography_entry =
                (b.role == Role::reference && b.component.anchor.starts_with("bib:")) ||
                b.text.find(kBibParaSep) != std::string::npos;
            if (bibliography_entry) {
                return wrap_bibliography_entry(b, width - dx, base, fonts);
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
    Block caption_block = b;
    const int caption_align = extra_of(b.appearance, 72, b.appearance.alignment);
    if (caption_align) {
        caption_block.appearance.alignment = caption_align;
    }
    const int cap_style = extra_of(b.appearance, 82, 0);
    if (cap_style == 2) {
        const int caption_margin_probe =
            std::max(extra_of(b.appearance, 71, 0), b.appearance.inset);
        const int probe_width = std::max(12, width - 2 * caption_margin_probe);
        caption_block.appearance.hangingIndent = std::min(probe_width / 4, base * 4);
    }
    const int cap_font = extra_of(b.appearance, 84, 0);
    const int caption_base = std::max(6, base - 1);
    if (cap_font == 1) {
        caption_block.appearance.size = std::max(6, caption_base - 2);
    } else if (cap_font == 2) {
        caption_block.appearance.face = int(Face::bold);
    } else if (cap_font == 3) {
        caption_block.appearance.face = int(Face::italic);
    }
    const int caption_margin =
        std::max(extra_of(b.appearance, 71, 0), b.appearance.inset);
    const int caption_width = std::max(12, width - 2 * caption_margin);
    auto caption = wrap(caption_block, caption_width, caption_base, fonts);
    const int gap = b.appearance.captionGap < 0 ? base / 2 : b.appearance.captionGap;
    int reserved = gap;
    for (auto& line : caption) {
        reserved += line.height;
    }
    if (reserved >= capacity) {
        throw flow::FrameFitError("figure caption too tall");
    }
    auto& img = b.image;
    const int want_height = extra_of(b.appearance, 68, 0);
    const int want_total = extra_of(b.appearance, 69, 0);
    const int want_scale = extra_of(b.appearance, 70, 0);
    const int want_width = extra_of(b.appearance, 80, 0);
    const int height_percent = extra_of(b.appearance, 81, 0);
    const bool sized = want_height > 0 || want_total > 0 || want_scale > 0 || want_width > 0 ||
                       height_percent > 0 || b.component.widthPercent != 100;
    auto scale = std::min((width * b.component.widthPercent / 100.) / img.width,
                          double(capacity - reserved) / img.height);
    constexpr double k_pixel_to_point = 72.0 / 96.0;
    const double natural_w = img.width * k_pixel_to_point;
    const double natural_h = img.height * k_pixel_to_point;
    const bool scale_only = want_scale > 0 && b.component.widthPercent == 100 && want_width <= 0 &&
                            want_height <= 0 && want_total <= 0 && height_percent <= 0;
    if (scale_only) {
        // graphicx scale is relative to the natural size (96 dpi pixels → pt), not column width.
        const double factor = want_scale / 100.0;
        scale = factor * k_pixel_to_point;
        scale = std::min(scale, double(width) / img.width);
        scale = std::min(scale, double(capacity - reserved) / img.height);
    } else if (want_scale > 0) {
        scale = std::min(scale, (want_scale / 100.0));
    }
    if (want_width > 0) {
        scale = std::min(scale, double(want_width) / img.width);
    }
    if (want_height > 0) {
        scale = std::min(scale, double(want_height) / img.height);
    }
    if (height_percent > 0) {
        scale = std::min(scale, double(img.height) * height_percent / 100.0 / img.height);
        if (!sized || b.component.widthPercent == 100) {
            scale = height_percent / 100.0;
        }
        scale = std::min(scale, double(width) / img.width);
        scale = std::min(scale, double(capacity - reserved) / img.height);
    }
    if (want_total > 0) {
        scale = std::min(scale, double(want_total) / img.height);
    }
    (void)sized;
    Line item{0, 0, base, ""};
    item.image = img;
    const int frame_w = img.refWidth > 0 ? img.refWidth : img.width;
    const int frame_h = img.refHeight > 0 ? img.refHeight : img.height;
    if (scale_only) {
        const double factor = want_scale / 100.0;
        item.drawWidth = std::max(1, int(std::lround(frame_w * factor)));
        item.drawHeight = std::max(1, int(std::lround(frame_h * factor)));
        item.imageDrawWidth = std::max(1, int(std::lround(img.width * factor)));
        item.imageDrawHeight = std::max(1, int(std::lround(img.height * factor)));
    } else {
        item.drawWidth = std::max(1, int(frame_w * scale));
        item.drawHeight = std::max(1, int(frame_h * scale));
        item.imageDrawWidth = std::max(1, int(img.width * scale));
        item.imageDrawHeight = std::max(1, int(img.height * scale));
    }
    if (frame_w > 0 && frame_h > 0) {
        item.imageShiftX = int(std::lround(img.pivotX * double(item.drawWidth) / frame_w));
        item.imageShiftY = int(std::lround(img.pivotY * double(item.drawHeight) / frame_h));
    }
    const int origin_align = extra_of(b.appearance, 83, 2);
    if (origin_align == 1) {
        item.x = caption_margin;
    } else if (origin_align == 3) {
        item.x = std::max(0, width - caption_margin - item.drawWidth);
    } else {
        item.x = (width - item.drawWidth) / 2;
    }
    const int image_height = item.drawHeight + gap;
    box.height = b.component.captionTop ? 0 : image_height;
    if (cap_style == 1 && !caption.empty()) {
        Box ruled{};
        ruled.height = 2;
        Line rule{0, 0, 1, "", Face::roman};
        const std::string path =
            "0 0 0 RG 0.6 w 0 0 m " + std::to_string(caption_width) + " 0 l S";
        rule.runs.push_back({0., 1., path});
        ruled.children.push_back(std::move(rule));
        ruled.place(box.children, caption_margin, box.height);
        box.height += ruled.height;
    }
    for (auto& line : caption) {
        line.place(box.children, caption_margin, box.height);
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
        if (row.line.color < 0) {
            row.line.color = b.appearance.color;
        }
        for (auto& child : row.children) {
            if (child.color < 0) {
                child.color = b.appearance.color;
            }
        }
            const int fill = b.appearance.background;
        const int mask = extra_of(b.appearance, 75, -1);
        // A mask drops the fill when the colours match. A different mask colour
        // replaces the band so the original fill is no longer painted.
        const int painted = mask >= 0 && fill >= 0 && fill != mask ? mask : fill;
        if (painted >= 0 && fill != mask && row.height > 0) {
            Line box{0, 0, b.appearance.size ? b.appearance.size : 10, "", Face::roman};
            box.color = painted;
            std::ostringstream paint;
            paint.imbue(std::locale::classic());
            paint << std::fixed << std::setprecision(3)
                  << ((painted >> 16) & 255) / 255.0 << ' ' << ((painted >> 8) & 255) / 255.0 << ' '
                  << (painted & 255) / 255.0 << " rg 0 " << -row.height << ' ' << width << ' '
                  << row.height << " re f";
            box.runs.push_back({0, 1, paint.str()});
            const int opacity = extra_of(b.appearance, 65, 100);
            const int blend = extra_of(b.appearance, 74, 0);
            if (opacity < 100 || blend == 1) {
                box.anchor = "blend";
                box.size = std::clamp(opacity, 0, 100);
                box.numberedBodyLine = blend == 1;
            }
            if (row.children.empty()) {
                Line text = row.line;
                text.y = text.size + row.rise;
                row.children.push_back(std::move(text));
            }
            row.children.insert(row.children.begin(), std::move(box));
        }
        decorate_box(row, b.appearance, width, b.component.indent * base);
        if (b.component.anchor == "marginpar") {
            row.line.anchor = "marginpar";
            for (auto& child : row.children) {
                child.anchor = "marginpar";
            }
        }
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
        throw flow::FrameFitError("equation column too narrow");
    }
    const double gap = lhs ? size * .32 : 0.;
    const double left_scale = lhs ? std::min(size / 1000., room * .43 / lhs) : 0.;
    const double left_width = lhs * left_scale;
    const int margin = std::max(0, int((room - left_width - gap - rhs * size / 1000.) / 2));
    const double axis = margin + left_width + gap;
    const int available = int(room - axis);
    for (auto i = begin; i < end; ++i) {
        const auto& block = blocks[i];
        const auto& b = block.formulas.back();
        const bool continues = lhs && i + 1 < end && blocks[i + 1].formulas.size() == 1;
        // A number should not split a formula that fits across the full
        // column. Keep the shared axis and give the tag its own baseline.
        const double natural = b.width * (size / 1000.);
        const bool full_row = labels && natural > available && axis + natural <= width;
        const int row_room = full_row ? width - int(axis) : available;
        auto cuts = flow::split(b, row_room, size);
        for (size_t j = 1; j < cuts.size(); ++j) {
            auto prev = cuts[j - 1];
            auto next = cuts[j];
            const double scale = std::min(size / 1000., double(row_room) / (next.x - prev.x));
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
            // Explicit leading replaces the default math padding, but never
            // reduce the box below the ascent and descent of either operand.
            const int ascent = int(std::ceil(up));
            const int ink = ascent + int(std::ceil(down));
            const bool explicit_height = block.appearance.lineHeight != 0;
            const int height = explicit_height
                                   ? std::max(ink, line_height(block.appearance, size, ink, i - begin))
                                   : ink + 2 * (size / 4);
            const int rise = ascent + (height - ink) / 2;
            Box row{std::move(line),
                    height,
                    j == 1 && (!explicit_height || i == begin) ? size / 3 : 0,
                    !last || continues,
                    rise - size};
            if (full_row && b.number && last) {
                Line tag{0, height + size, size, "", Face::roman};
                tag.color = row.line.color;
                tag.runs.push_back(std::move(row.line.runs.back()));
                row.line.runs.pop_back();
                row.line.y = rise;
                row.children.push_back(std::move(row.line));
                row.children.push_back(std::move(tag));
                row.line = {};
                row.height += size + (size + 3) / 4;
            }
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
            if (last && i + 1 == end) {
                row.after = std::max(0, block.appearance.marginBottom) +
                            padding_or_zero(block.appearance.paddingBottom);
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
            throw flow::FrameFitError("panel columns too narrow");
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
                throw flow::FrameFitError("panel weight leaves no room for image");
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
    if (!body.sequentialColumns && columns > 1 && fits(capacity)) {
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
        if (row.height + row.noteHeight > page.available_height) {
            throw std::runtime_error("front matter too tall");
        }
        if (top != page.profile.margin) {
            top += std::max(row.gap, after);
        }
        if (top + row.height + row.noteHeight > footer.top) {
            result.pages.emplace_back();
            top = page.profile.margin;
            footer = {page.bottom, {}};
        }
        row.place(result.pages.back(), page.left(result.pages.size()), top);
        top += row.height;
        after = row.after;
        if (!row.notes.empty()) {
            const int limit = footer.top;
            const int note_top = limit - row.noteHeight;
            const auto previous = footer.lines.size();
            const auto first = result.pages.back().size();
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
            footer.top = note_top;
            for (size_t i = first; i < result.pages.back().size(); ++i)
                footer.lines.push_back(i);
            footer.stack(result.pages.back(), previous, limit, page.bottom);
        }
    }
}

static size_t append_grid(flow::VBox& body, const Document& doc, const PageGeometry& page,
                          const Block& block, size_t index, int track_width) {
    const auto& style = block.appearance;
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
    return end;
}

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
             std::deque<WideFloat>& pending) {
    const int count = static_cast<int>(page.regions.size());
    flow::PaginationPass pass(memo, body, count);
    size_t at = 0;
    // A spanning top float is eligible once both columns have passed its
    // source position. Reserve its full height before balancing the next sheet.
    while (at < body.size() || !pending.empty()) {
        while (!pending.empty() && pending.front().after_row <= at) {
            const auto& box = pending.front().box;
            if (top + box.height > footer.top) {
                // Leave the next float queued while prose fills the space
                // below an earlier float. Drain the queue after the last row.
                if (at < body.size() && top > page.profile.margin) break;
                result.pages.emplace_back();
                top = page.profile.margin;
                footer = {page.bottom, {}};
            }
            box.place(result.pages.back(), page.left(result.pages.size()), top);
            top += box.height + std::max(box.gap, box.after);
            pending.pop_front();
        }
        if (at == body.size())
            return top;
        const int limit = footer.top;
        const auto previous_notes = footer.lines.size();
        int capacity = limit - top;
        body.begin_page(at);
        const auto* saved = pending.empty() && body.stable_page() ? pass.lookup(at, capacity) : nullptr;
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
            plan.balancedHeight = capacity;
        }
        for (int c = 0; c < count && at < body.size(); ++c) {
            const auto& frame = page.regions[c].bounds;
            if (saved && !plan.ends[c]) {
                break;
            }
            const auto end = saved ? start + plan.ends[c] : body.fit_column(
                at, capacity, pending.empty() ? SIZE_MAX : pending.front().after_row);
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
                                         page.left(result.pages.size()) + frame.x,
                                         top,
                                         limit,
                                         frame.width,
                                         &footer,
                                         true,
                                         nullptr,
                                         top + plan.balancedHeight));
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
        if (at == body.size() && pending.empty()) {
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

struct flow::ShapedParagraph {
    bool rtl = false;
    std::vector<cjk::Unit> units;

    ShapedParagraph(const Block& b, Face face, const Fonts& fonts)
        : units(cjk::shape(b, face, fonts, rtl)) {}
};

bool flow::fill_shaped(const Block& block, const Fonts& fonts, Position& cursor, BlockRef ref,
                       RegionCursor& area, int base, std::shared_ptr<const ShapedParagraph>& cache,
                       const FragmentSink& emit) {
    const Face face = block.level ? Face::bold : Face::roman;
    const int size = block.level ? base + (7 - block.level) * base / 8 : base;
    if (!cache) {
        // Plain flows have no style rules. Do not inherit a previous article's language.
        engine::set_shape_options(false, "en");
        cache = std::make_shared<const ShapedParagraph>(block, face, fonts);
    }
    ActiveFlow state{cache->units, cache->rtl, cursor, ref, area, emit};
    unicode_wrap(block, 0, base, size, face, false, false, fonts, false, &state);
    if (!state.stopped || cursor.byte == block.text.size()) {
        cursor = {cursor.occurrence + 1, 0};
        cache.reset();
    }
    return !state.stopped;
}

std::vector<flow::Box> flow::reading_lines(const Block& block,
                                           int width,
                                           int size,
                                           const std::vector<FontResource>& fonts) {
    return wrap(block, width, size, fonts);
}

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
    // The byline grid is independent of the number of body columns.
    const auto byline = blocks[first].appearance.resolved(page.profile.target);
    const int requested = engine::extra(byline, engine::authorColumns, page.profile.columns);
    const int measure = engine::extra(byline, engine::authorMinWidth, 18 * page.profile.size);
    const int count = std::clamp((page.content_width + gap) / (measure + gap), 1, requested);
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

struct MeasureContext {
    Target target;
    int width, size, capacity;
    bool last;

    bool operator==(const MeasureContext&) const = default;
};

struct MeasuredParagraph {
    MeasureContext context;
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

    void remember(size_t index, MeasureContext context, const std::vector<flow::Box>& rows) {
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
            entries.emplace(index, MeasuredParagraph{context, rows, bytes}).second) {
            retained += bytes;
        }
    }
};
} // namespace

static bool framed_listing_line(const Line& line) {
    if (line.drawWidth) {
        return false;
    }
    auto starts_bar = [](std::string_view text) {
        return text.size() >= 2 && text[0] == '|' && text[1] == ' ';
    };
    if (starts_bar(line.text)) {
        return true;
    }
    return !line.runs.empty() && starts_bar(line.runs.front().content);
}

static double framed_bar_right(const Line& line) {
    if (line.runs.empty() || !framed_bar_run(line.runs.back())) {
        return listing_line_width(line);
    }
    const auto& bar = line.runs.back();
    return bar.offset + listing_run_width(line, bar);
}

static void pad_framed_listing_line(Line& line, double target_right) {
    if (line.runs.empty() || !framed_bar_run(line.runs.back())) {
        return;
    }
    auto& bar = line.runs.back();
    bar.offset += target_right - (bar.offset + listing_run_width(line, bar));
}

static void align_framed_listing_lines(Layout& layout) {
    for (auto& page : layout.pages) {
        size_t i = 0;
        while (i < page.size()) {
            if (!framed_listing_line(page[i])) {
                ++i;
                continue;
            }
            const size_t start = i;
            while (i < page.size() && framed_listing_line(page[i])) {
                ++i;
            }
            for (size_t j = start; j < i; ++j) {
                isolate_framed_bar_run(page[j]);
            }
            double target = 0;
            for (size_t j = start; j < i; ++j) {
                target = std::max(target, framed_bar_right(page[j]));
            }
            for (size_t j = start; j < i; ++j) {
                pad_framed_listing_line(page[j], target);
            }
        }
    }
}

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
        // Listing keywords and comments paint styled spans on a mono line.
        // Courier/Helvetica base slots stay visibly bold or italic; embedded
        // regular Latin faces would ignore the span style in export.
        if (base == Face::mono && face != Face::mono) {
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
                    throw flow::FrameFitError("footnote opening and reference exceed column height");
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
                page.regions.size() == 2 && row.x >= left + page.regions[1].bounds.x;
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

// A row number only has meaning at the width where it was measured.
struct PreparedBody {
    flow::VBox boxes;
    std::map<size_t, size_t> starts; // first row -> source block
    size_t resumeBlock = 0, resumeByte = 0;
    size_t first = 0, limit = 0;
    std::map<std::string, const Block*> notes;
};

static void
resume_paragraph(Block& block, size_t byte, std::map<std::string, const Block*>& notes) {
    const auto prefix = std::string_view(block.text).substr(0, byte);
    const auto formulas = std::ranges::count(prefix, char(1));
    block.formulas.erase(block.formulas.begin(), block.formulas.begin() + formulas);
    for (const auto& link : block.links)
        if (size_t(link.start) < byte)
            notes.erase(link.target);
    auto trim = [cut = static_cast<int>(byte)](auto& spans) {
        std::erase_if(spans, [cut](const auto& span) { return span.end <= cut; });
        for (auto& span : spans) {
            span.start = std::max(0, span.start - cut);
            span.end -= cut;
        }
    };
    trim(block.links);
    trim(block.appearance.spans);
    block.text.erase(0, byte);
    block.component.anchor.clear();
    block.appearance.firstIndent = std::max(0, block.appearance.hangingIndent);
}

static Layout article_base(const Document& doc, Profile profile) {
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
    return result;
}

static Layout compose_article(const Document& doc,
                              Profile profile,
                              Measurements* cache,
                              PreparedBody* prepared = nullptr,
                              flow::Rect measure = {}) {
    // A paper has one title. Its resolved settings govern the entire page sequence.
    const auto title = doc.article && !doc.blocks.empty()
                           ? doc.blocks.front().appearance.resolved(profile.target)
                           : Appearance{};
    body_mono = false;
    auto page =
        prepared ? PageGeometry(profile, measure)
                 : PageGeometry(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
    Layout result = prepared ? Layout{} : article_base(doc, profile);
    if (prepared)
        result.pages.emplace_back();
    const Target origin = profile.target;
    std::vector<Target> page_sizes{origin};
    std::vector<Profile> page_profiles{profile};
    std::vector<Profile> saved_profiles;
    auto sync_pages = [&] {
        while (page_sizes.size() < result.pages.size()) {
            page_sizes.push_back(profile.target);
        }
        while (page_profiles.size() < result.pages.size()) {
            page_profiles.push_back(profile);
        }
    };
    int top = profile.margin;
    int after = 0;
    int body_gap = profile.size;
    flow::VBox body;
    auto wide_profile = profile;
    wide_profile.columns = 1;
    auto wide = prepared ? page : PageGeometry(wide_profile, 0);
    bool spanning = false;
    std::deque<WideFloat> pending;
    // Spanning transitions can reuse the gap above an existing footer.
    flow::PageFooter footer{page.bottom, {}};
    // Close and balance the preceding columns before changing the available
    // width. Consecutive spanning captions and figures stay in the same flow.
    auto flush = [&] {
        if (!body.size()) {
            return;
        }
        const auto& geometry = spanning ? wide : page;
        const int alignment = engine::extra(title, engine::justifyColumns, -1);
        body.justifyColumns = alignment == 1;
        body.alignTop = alignment == 0;
        body.sequentialColumns = engine::extra(title, engine::sequentialColumns, 0);
        body.topFloatLimit = engine::extra(title, engine::topFloatLimit, 0);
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
            body, geometry, result, top + gap, footer, cache ? &cache->pagination : nullptr, pending);
        sync_pages();
        body = flow::VBox{};
        after = 0;
        body_gap = profile.size;
    };
    std::map<std::string, const Block*> notes;
    if (prepared) {
        notes = std::move(prepared->notes);
    } else {
        for (const auto& b : doc.blocks) {
            if (b.role == Role::footnote)
                notes.emplace(b.component.anchor, &b);
        }
    }
    size_t caption = 0;
    std::string_view caption_command;
    size_t deferred_panel_caption = doc.blocks.size();
    int previous_break = 0;
    const auto limit = prepared ? prepared->limit : doc.blocks.size();
    for (size_t index = prepared ? prepared->first : 0; index < limit; ++index) {
        Block scratch{};
        Block listed = resolve_style(doc.blocks[index], profile.target, scratch);
        if (listed.text.starts_with("[margin]") && extra_of(listed.appearance, 78, 0)) {
            continue;
        }
        if (listed.text.starts_with("[margin]")) {
            listed.text.erase(0, 8);
            while (!listed.text.empty() && listed.text.front() == ' ') {
                listed.text.erase(listed.text.begin());
            }
            if (listed.text.empty()) {
                listed.text = "note";
            }
            listed.component.anchor = "marginpar";
            listed.appearance.size = 7;
        }
        if (prepared && (listed.component.command == "geometry" ||
                         listed.component.command == "restoregeometry"))
            continue;
        if (prepared && prepared->resumeByte && index == prepared->resumeBlock)
            resume_paragraph(listed, prepared->resumeByte, notes);
        const Block& block = listed;
        if (block.role == Role::footnote) {
            continue;
        }
        if (block.component.command == "restoregeometry") {
            flush();
            if (!saved_profiles.empty()) {
                profile = saved_profiles.back();
                saved_profiles.pop_back();
            }
            page = PageGeometry(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
            wide_profile = profile;
            wide_profile.columns = 1;
            wide = PageGeometry(wide_profile, 0);
            if (!result.pages.back().empty()) {
                result.pages.emplace_back();
            }
            sync_pages();
            if (result.pages.back().empty()) {
                page_profiles.back() = profile;
                page_sizes.back() = profile.target;
            }
            top = profile.margin;
            continue;
        }
        if (block.component.command == "geometry") {
            flush();
            saved_profiles.push_back(profile);
            int uniform = -1, top_m = -1, right_m = -1, bottom_m = -1, left_m = -1, cols = 0,
                size = 0, page_w = -1, page_h = -1;
            std::istringstream spec(block.text);
            std::string tag;
            spec >> tag >> uniform >> top_m >> right_m >> bottom_m >> left_m >> cols >> size >>
                page_w >> page_h;
            if (uniform >= 0) {
                profile.margin = uniform;
                profile.left = profile.right = profile.bottom = -1;
            }
            if (top_m >= 0) {
                profile.margin = top_m;
            }
            if (right_m >= 0) {
                profile.right = right_m;
            }
            if (bottom_m >= 0) {
                profile.bottom = bottom_m;
            }
            if (left_m >= 0) {
                profile.left = left_m;
            }
            if (cols >= 1 && cols <= 4) {
                profile.columns = cols;
            }
            if (size >= 6 && size <= 48) {
                profile.size = size;
            }
            if (page_w >= 120 && page_h >= 120 && page_w <= 20000 && page_h <= 20000) {
                profile.target = {page_w, page_h};
                profile.media = {};
            }
            page = PageGeometry(profile, title.columnGap < 0 ? profile.columnGap : title.columnGap);
            wide_profile = profile;
            wide_profile.columns = 1;
            wide = PageGeometry(wide_profile, 0);
            if (!result.pages.back().empty()) {
                result.pages.emplace_back();
            }
            sync_pages();
            if (result.pages.back().empty()) {
                page_profiles.back() = profile;
                page_sizes.back() = profile.target;
            }
            top = profile.margin;
            continue;
        }
        if (prepared)
            prepared->starts[body.size()] = index;
        // Carry forced breaks to the next visible block. A trailing request
        // creates no page, and a page request subsumes a column request.
        // At a shared boundary, page outranks column, then avoid and auto.
        const auto& style = block.appearance;
        const int boundary = std::max({previous_break, style.breakBefore, style.groupBefore});
        const int after_policy = std::max(style.breakAfter, style.groupAfter);
        previous_break = std::max(0, after_policy - 1);
        if (!prepared && block.role == Role::author && !body.size() && !boundary &&
            !previous_break) {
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
        if (prepared)
            front = false;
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
        const bool caption_notes = block.role == Role::figure && !block.component.panelCount &&
            std::ranges::any_of(block.links, [&](const auto& link) {
                return notes.contains(link.target);
            });
        if (full_width && !spanning && !prepared && body.size() && !boundary &&
            !after_policy && style.floating == 1 && block.role == Role::figure &&
            !block.component.panelCount && !style.groupKeep && caption_command.empty()) {
            auto rows = block_boxes(block, page.content_width, page.profile.size,
                                    page.available_height, true, doc.fonts);
            // A short caption note travels below its spanning float. Trial
            // layout must not consume notes needed by the split-flow fallback.
            bool ready = rows.size() == 1 && rows.front().height <= page.available_height &&
                         !rows.front().noteHeight;
            if (ready && caption_notes) {
                auto remaining = notes;
                std::vector<Box> trial(1);
                for (const auto& link : block.links)
                    trial.front().line.links.push_back({0, 0, link.target});
                attach_footnotes(trial, remaining, doc, page, page.content_width);
                auto& box = rows.front();
                ready = !box.children.empty() && trial.size() == 1 &&
                        box.height + trial.front().noteHeight <= page.available_height;
                if (ready) {
                    for (auto& line : trial.front().notes) {
                        line.y += box.height;
                        box.children.push_back(std::move(line));
                    }
                    box.height += trial.front().noteHeight;
                    notes = std::move(remaining);
                }
            }
            if (ready) {
                auto& box = rows.front();
                if (!block.component.anchor.empty()) {
                    auto& first = box.children.empty() ? box.line : box.children.front();
                    first.anchor = block.component.anchor;
                }
                pending.push_back({body.size(), std::move(box)});
                continue;
            }
        }
        // A caption and a short spanning table can share the same top queue
        // as figures. Measure separately so a split table keeps its normal
        // continuation headers and the preceding columns remain untouched.
        if (full_width && !spanning && !prepared && body.size() && !boundary &&
            !after_policy && !style.groupKeep && style.floating == 1 &&
            block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].role == Role::tableHead &&
            !block.component.command.empty() &&
            doc.blocks[index + 1].component.command == block.component.command) {
            Block head_scratch{};
            const auto& head = resolve_style(doc.blocks[index + 1], profile.target, head_scratch);
            const auto& look = head.appearance;
            if (look.columnSpan == 2 && look.floating == 1 && !look.breakBefore &&
                !look.breakAfter && !look.groupAfter && !look.groupKeep) {
                flow::VBox candidate;
                auto rows = block_boxes(block, page.content_width, page.profile.size,
                                        page.available_height, false, doc.fonts);
                if (!rows.empty() && !block.component.anchor.empty()) {
                    auto& first = rows.front();
                    (first.children.empty() ? first.line : first.children.front()).anchor =
                        block.component.anchor;
                }
                for (auto& row : rows) candidate.append(std::move(row));
                const auto end = append_grid(candidate, doc, page, head, index + 1, page.content_width);
                const auto tail = doc.blocks[end - 1].appearance.resolved(profile.target);
                if (!tail.breakAfter && !tail.groupAfter && !tail.groupKeep) {
                    candidate.float_group(0, 1, page.available_height);
                    if (candidate.size() == 1) {
                        pending.push_back({body.size(), std::move(candidate).take_single_float()});
                        index = end - 1;
                        caption_command = {};
                        continue;
                    }
                }
            }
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
        if (block.component.style == NodeStyle::heading && index + 1 < limit &&
            doc.blocks[index + 1].component.panelCount &&
            block.component.command == doc.blocks[index + 1].component.command) {
            deferred_panel_caption = index;
            caption = body.size();
            caption_command = block.component.command;
            continue;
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
            {
                Block tail_scratch{};
                const auto& tail =
                    resolve_style(doc.blocks[end - 1], profile.target, tail_scratch).appearance;
                const int policy = std::max({after_policy, tail.breakAfter, tail.groupAfter});
                previous_break = std::max(0, policy - 1);
                body.group_breaks(group_start, true, tail.groupKeep == 2, policy == 1);
                index = end - 1;
            }
            continue;
        }
        if (block.role == Role::tableHead && block.component.command.empty()) {
            const int base = style.size ? style.size + 1 : page.profile.size;
            const int left = left_inset(style, track_width);
            const int inner = content_width(style, track_width);
            std::vector<Box> table;
            table.push_back(grid_row(block,
                                    inner,
                                    base,
                                    false,
                                    doc.fonts,
                                    block.component.grid,
                                    &block.appearance));
            size_t end = index + 1;
            while (end < doc.blocks.size() && doc.blocks[end].role == Role::tableRow &&
                   doc.blocks[end].component.command.empty()) {
                Block row_scratch{};
                const auto& row_block = resolve_style(doc.blocks[end++], profile.target, row_scratch);
                const int row_base = row_block.appearance.size ? row_block.appearance.size + 1
                                                              : page.profile.size;
                table.push_back(grid_row(row_block,
                                         inner,
                                         row_base,
                                         false,
                                         doc.fonts,
                                         block.component.grid,
                                         &row_block.appearance));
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
            const auto end = append_grid(body, doc, page, block, index, track_width);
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
                // The heading is now below its panels. Its implicit keep
                // applies to the panels, not the next paragraph.
                if (!caption_rows.empty()) {
                    caption_rows.back().avoidAfter = caption_block.appearance.breakAfter == 1;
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
            const int note_width = extra_of(block.appearance, 64, 0);
            const int box_width = block.component.anchor == "marginpar" && note_width > 0
                                      ? std::min(front ? page.content_width : track_width, note_width)
                                      : (front ? page.content_width : track_width);
            const int box_size =
                block.component.anchor == "marginpar" ? 7 : page.profile.size;
            const bool last = index + 1 == doc.blocks.size() ||
                              doc.blocks[index + 1].role != Role::tableRow;
            const MeasureContext context{profile.target, box_width, box_size,
                                         page.available_height, last};
            if (memoize) {
                auto hit = cache->entries.find(index);
                if (hit != cache->entries.end() && hit->second.context == context) {
                    ++cache->reused;
                    return hit->second.lines;
                }
                cache->erase(index);
            }
            // Reserve the caption's notes before scaling the image. As with body
            // text, only the first callout owns the note and any continuation.
            std::vector<Box> note_rows;
            if (caption_notes) {
                note_rows.emplace_back();
                for (const auto& link : block.links)
                    note_rows.front().line.links.push_back({0, 0, link.target});
                attach_footnotes(note_rows, notes, doc, page, box_width);
            }
            const int reserved = caption_notes ? note_rows.front().noteHeight : 0;
            auto rows = block_boxes(block, box_width, box_size, page.available_height - reserved,
                                    last, doc.fonts);
            if (caption_notes) {
                auto& figure = rows.front();
                figure.noteHeight = reserved;
                figure.notes = std::move(note_rows.front().notes);
                if (note_rows.size() > 1) {
                    note_rows.back().after = std::exchange(figure.after, 0);
                    figure.avoidAfter = note_rows.front().avoidAfter;
                    std::move(note_rows.begin() + 1, note_rows.end(), std::back_inserter(rows));
                }
            }
            if (memoize) {
                cache->remember(index, context, rows);
            }
            return rows;
        };
        auto rows = measure();
        if (is_paragraph(block) || package_note_prose(block) || block.role == Role::author || block.role == Role::abstract ||
            (block.role == Role::normal && block.level >= 2)) {
            if (is_paragraph(block) &&
                (block.formulas.empty() || !block.formulas.front().display)) {
                for (auto& row : rows) {
                    auto& line = row.children.empty() ? row.line : row.children.front();
                    line.numberedBodyLine = title.lineNumbers != 0;
                    line.paragraphRow = true;
                    line.paragraphStart = &row == &rows.front();
                    line.paragraphEnd = &row == &rows.back();
                }
            }
            attach_footnotes(rows, notes, doc, page, track_width);
        }
        if (!rows.empty() && doc.article) {
            const auto display = [](const Block& b) {
                return !b.formulas.empty() && b.formulas.front().display;
            };
            auto& first = rows.front();
            if (block.level >= 2) {
                first.stretchBefore = std::max(0, first.gap);
            } else if (index && is_paragraph(block) && !display(block) &&
                       is_paragraph(doc.blocks[index - 1]) && !display(doc.blocks[index - 1])) {
                first.stretchBefore = std::max(1, page.profile.size / 3);
            }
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
                if (is_paragraph(block)) {
                    auto& first = rows.front();
                    first.paragraphStart = true;
                    first.boundedBefore = extra_of(style, engine::minMarginTop, -1) >= 0 ||
                                          extra_of(style, engine::maxMarginTop, -1) >= 0;
                    rows.back().boundedAfter = extra_of(style, engine::minMarginBottom, -1) >= 0 ||
                                               extra_of(style, engine::maxMarginBottom, -1) >= 0;
                    auto bounds = [&](int natural, int pad, int low, int high) {
                        pad = std::min(pad, natural);
                        const int margin = natural - pad;
                        int upper = extra_of(style, high, 2 * margin);
                        int lower = extra_of(style, low, std::min(margin, upper));
                        return std::pair{pad + lower, pad + std::max(lower, upper)};
                    };
                    const auto [low, high] = bounds(first.gap, padding_or_zero(style.paddingTop),
                                                    engine::minMarginTop, engine::maxMarginTop);
                    first.preferredGap = std::clamp(first.gap, low, high);
                    first.gap = low;
                    first.gapMax = high;
                    auto& last = rows.back();
                    const auto [afterMin, afterMax] =
                        bounds(last.after, padding_or_zero(style.paddingBottom),
                               engine::minMarginBottom, engine::maxMarginBottom);
                    last.afterMin = afterMin;
                    last.afterMax = afterMax;
                    last.after = std::clamp(last.after, afterMin, afterMax);
                }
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
        // At a page boundary ordinary paragraph glue is discarded. An explicit
        // title offset is part of the first-page design and must still fit.
        const bool title_start = block.level == 1 && result.pages.size() == 1 &&
                                 top == profile.margin && !rows.empty();
        if (title_start && style.marginTop > 0 &&
            style.marginTop <= page.bottom - top - rows.front().height) {
            top += style.marginTop;
            rows.front().gap = 0;
        }
        const int above = engine::extra(title, engine::ruleAbove);
        const int below = engine::extra(title, engine::ruleBelow);
        const int before_gap = engine::extra(title, engine::ruleAboveGap);
        const int after_gap = engine::extra(title, engine::ruleBelowGap);
        auto rule = [&](int y, int thickness) {
            Line bar{page.left(result.pages.size()), y, 1, "", Face::roman};
            bar.runs.push_back({0, 1, "0 0 " + std::to_string(page.content_width) + " " +
                                      std::to_string(thickness) + " re f"});
            result.pages.back().push_back(std::move(bar));
        };
        if (title_start && above && top >= above + before_gap)
            rule(top - before_gap, above);
        place_front_matter(rows, page, result, top, after, footer);
        if (title_start && below && result.pages.size() == 1 && top + after_gap + below <= page.bottom) {
            rule(top + after_gap + below, below);
            after = std::max(after_gap + below, after);
        }
    }
    if (!prepared)
        flush();
    if (!prepared && !notes.empty()) {
        throw std::runtime_error("unplaced footnote");
    }
    if (prepared) {
        body.resolve_groups(page.available_height);
        prepared->boxes = std::move(body);
        return result;
    }
    if (title.lineNumbers) {
        add_line_numbers(result, page, title.lineNumbers);
    }
    add_running_heads(result, doc, page, title.runningHead);
    if (!title.folio) {
        add_page_numbers(result, profile);
    }
    const Appearance furniture =
        doc.blocks.empty() ? Appearance{} : doc.blocks.front().appearance.resolved(profile.target);
    const int page_color = extra_of(furniture, 60, extra_of(title, 60, -1));
    const int frame = extra_of(furniture, 61, extra_of(title, 61, 0));
    const int margin_notes = extra_of(furniture, 64, extra_of(title, 64, 0));
    const bool sided = extra_of(furniture, 66, extra_of(title, 66, 0)) != 0;
    sync_pages();
    for (size_t n = 0; n < result.pages.size(); ++n) {
        auto& lines = result.pages[n];
        const Profile& sheet = n < page_profiles.size() ? page_profiles[n] : profile;
        if (frame) {
            const int inset = 2;
            const int left =
                std::max(0, sheet.left_margin() + ((n + 1) % 2 ? sheet.gutter : 0) - inset);
            const int top = std::max(0, sheet.margin - inset);
            Line box{left, top, 0, "", Face::roman};
            box.anchor = "showframe";
            const int fw = std::min(sheet.target.width - left,
                                    sheet.target.width - sheet.left_margin() - sheet.right_margin() -
                                        sheet.gutter + inset * 2);
            const int fh = std::min(sheet.target.height - top,
                                    sheet.target.height - sheet.margin - sheet.bottom_margin() +
                                        inset * 2);
            box.runs.push_back({0, 1,
                                "0.8 0.1 0.1 RG 0.6 w 0 0 " + std::to_string(fw) + " " +
                                    std::to_string(-fh) + " re S"});
            lines.insert(lines.begin(), std::move(box));
        }
        if (extra_of(furniture, 77, extra_of(title, 77, 0))) {
            const int mark = 14;
            const int w = sheet.target.width;
            const int h = sheet.target.height;
            Line crop{0, 0, 0, "", Face::roman};
            crop.anchor = "showframe";
            auto stroke = [&](int x1, int y1, int x2, int y2) {
                return std::to_string(x1) + " " + std::to_string(-y1) + " m " + std::to_string(x2) +
                       " " + std::to_string(-y2) + " l S ";
            };
            crop.runs.push_back({0, 1,
                                 "0 0 0 RG 0.5 w " + stroke(0, 8, mark, 8) + stroke(8, 0, 8, mark) +
                                     stroke(w - mark, 8, w, 8) + stroke(w - 8, 0, w - 8, mark) +
                                     stroke(0, h - 8, mark, h - 8) + stroke(8, h - mark, 8, h) +
                                     stroke(w - mark, h - 8, w, h - 8) +
                                     stroke(w - 8, h - mark, w - 8, h)});
            lines.insert(lines.begin(), std::move(crop));
        }
        if (page_color >= 0) {
            Line fill{0, 0, 0, "", Face::roman};
            fill.anchor = "pagecolor";
            fill.color = page_color;
            lines.insert(lines.begin(), std::move(fill));
        }
        if (sided && n % 2 == 1) {
            const int shift = sheet.left_margin() - sheet.right_margin();
            for (auto& line : lines) {
                if (line.anchor != "pagecolor" && line.anchor != "showframe" &&
                    line.anchor != "marginpar") {
                    line.x -= shift;
                }
            }
        }
        const int note_width = std::max(margin_notes, 36);
        const int body_right = sheet.target.width - sheet.right_margin();
        for (auto& line : lines) {
            if (line.anchor != "marginpar") {
                continue;
            }
            line.face = Face::italic;
            int note_x = body_right + 8;
            if (extra_of(furniture, 76, extra_of(title, 76, 0)) || (sided && n % 2 == 1)) {
                note_x = 2;
            }
            if (note_x + note_width > sheet.target.width - 2) {
                note_x = std::max(2, sheet.target.width - note_width - 2);
            }
            line.x = note_x;
            line.color = line.color < 0 ? 0x555555 : line.color;
            line.anchor.clear();
        }
        if (n < page_sizes.size() && page_sizes[n] != origin) {
            Line size_mark{page_sizes[n].width, page_sizes[n].height, 0, "", Face::roman};
            size_mark.anchor = "pagesize";
            lines.insert(lines.begin(), std::move(size_mark));
        }
    }
    bind_reference_returns(result);
    embed_labels(result);
    align_framed_listing_lines(result);
    return result;
}

Layout typeset(const Document& doc, Profile profile) {
    return compose_article(doc, profile, nullptr);
}

struct flow::LayoutObject::Impl {
    struct Cursor {
        size_t block = 0, byte = 0, row = 0;
        int pinnedWidth = 0;
        int cachedWidth = 0;
        size_t cachedRow = 0;
        auto operator<=>(const Cursor&) const = default;
    };

    struct FramePlan {
        Cursor input, output;
        Region region;
        size_t through = 0;
        SplitStatus status = SplitStatus::no_fit;
        std::vector<Line> lines;
        bool valid = true;
    };

    std::vector<FramePlan> plans;
    std::vector<Container> containers;
    size_t through = 0;
    LogicalView view;
    Profile profile;
    LayoutNode root;
    bool whole = false;
    LayoutStats counters;
    std::shared_ptr<const BreakToken::Identity> owner = std::make_shared<BreakToken::Identity>();
    int height = 0;

    struct NodeState {
        size_t first = 0, limit = 0;
        int left = 0, right = 0;
        int boundary = 0;
        std::map<std::string, const Block*> notes;
        // A null entry is a known geometry rejection at this width.
        std::map<int, std::unique_ptr<PreparedBody>> widths;
    };

    std::deque<NodeState> states;
    std::unique_ptr<PreparedBody> suffix;
    int suffixWidth = 0;
    std::vector<Cursor> cursors{{}};
    std::map<Cursor, size_t> ids;

    explicit Impl(const LogicalView& source) : view(source), profile{} {}

    size_t checkpoint(Cursor cursor) {
        auto [it, added] = ids.emplace(cursor, cursors.size());
        if (added)
            cursors.push_back(cursor);
        return it->second;
    }

    size_t group_end(size_t index) const {
        const auto& blocks = view.document().blocks;
        const auto& b = blocks[index];
        size_t end = index + 1;
        if (b.component.style == NodeStyle::aligned) {
            while (end < blocks.size() && blocks[end].component.style == NodeStyle::aligned &&
                   !blocks[end].component.indent)
                ++end;
        } else if (b.role == Role::tableHead) {
            while (end < blocks.size() && blocks[end].role == Role::tableRow &&
                   blocks[end].component.command == b.component.command)
                ++end;
        } else if (b.component.panelCount) {
            end = index + b.component.panelCount;
        } else if (b.component.style == NodeStyle::heading && end < blocks.size() &&
                   !b.component.command.empty() &&
                   blocks[end].component.command == b.component.command) {
            const auto& next = blocks[end];
            if (next.component.panelCount || next.role == Role::tableHead ||
                next.role == Role::figure || next.component.style == NodeStyle::drawing)
                end = group_end(end);
        }
        return end;
    }

    void build_tree(std::optional<size_t> block) {
        const auto& blocks = view.document().blocks;
        whole = !block;
        root.first = block.value_or(0);
        root.limit = block ? group_end(*block) : blocks.size();
        std::map<std::string, const Block*> notes;
        for (const auto& b : blocks)
            if (b.role == Role::footnote)
                notes.emplace(b.component.anchor, &b);
        int after = 0;
        for (size_t i = root.first; i < root.limit;) {
            const auto& b = blocks[i];
            if (b.role == Role::footnote || b.component.command == "geometry" ||
                b.component.command == "restoregeometry") {
                ++i;
                continue;
            }
            const auto style = b.appearance.resolved(profile.target);
            auto& state = states.emplace_back();
            state.boundary = std::max({after, style.breakBefore, style.groupBefore});
            auto end = group_end(i);
            auto tail = blocks[end - 1].appearance.resolved(profile.target);
            // Keep chains have to be resolved together, before fitting a frame.
            while (end < root.limit && tail.groupKeep == 2) {
                end = group_end(end);
                tail = blocks[end - 1].appearance.resolved(profile.target);
            }
            after = std::max({0,
                              tail.breakAfter - 1,
                              tail.groupAfter - 1,
                              style.breakAfter - 1,
                              style.groupAfter - 1});
            state.first = i;
            state.limit = end;
            auto& node = root.children.emplace_back(LayoutNode{i, end, {}});
            node.groupIndex = states.size() - 1;
            for (auto j = i; j < end; ++j) {
                if (end > i + 1)
                    node.children.push_back({j, j + 1, {}, NodeKind::source});
                if (!is_paragraph(blocks[j]) && blocks[j].role != Role::author &&
                    blocks[j].role != Role::abstract && blocks[j].role != Role::figure)
                    continue;
                for (const auto& link : blocks[j].links) {
                    // Assign the definition to the first citing object once.
                    if (auto found = notes.find(link.target); found != notes.end())
                        state.notes.insert(notes.extract(found));
                }
            }
            i = end;
        }
        if (!block && !notes.empty())
            throw std::runtime_error("unplaced footnote");
    }

    void nest(std::span<const Container> containers) {
        root.kind = NodeKind::root;
        if (containers.empty())
            return;
        auto groups = std::move(root.children);
        root.children.clear();
        size_t at = 0;
        auto visit = [&](auto&& self,
                         LayoutNode& parent,
                         std::span<const Container> children,
                         int left,
                         int right,
                         unsigned depth) -> void {
            if (depth > 64)
                throw std::invalid_argument("container nesting exceeds 64");
            auto appendUntil = [&](size_t limit) {
                while (at < groups.size() && groups[at].first < limit) {
                    if (groups[at].limit > limit)
                        throw std::invalid_argument("container splits a measurement group");
                    states[at].left = left;
                    states[at].right = right;
                    parent.children.push_back(std::move(groups[at++]));
                }
            };
            auto previous = parent.first;
            for (const auto& c : children) {
                if (c.first < previous || c.limit <= c.first || c.limit > parent.limit ||
                    c.left < 0 || c.right < 0 || c.left > profile.target.width - left ||
                    c.right > profile.target.width - right ||
                    left + right + c.left + c.right >= profile.target.width)
                    throw std::invalid_argument("invalid container range or insets");
                appendUntil(c.first);
                auto& child = parent.children.emplace_back(
                    LayoutNode{c.first, c.limit, {}, NodeKind::container, c.left, c.right});
                self(self, child, c.children, left + c.left, right + c.right, depth + 1);
                if (child.children.empty())
                    throw std::invalid_argument("empty layout container");
                previous = c.limit;
            }
            appendUntil(parent.limit);
        };
        visit(visit, root, containers, 0, 0, 0);
    }

    const PreparedBody* measure(size_t index, int width, Cursor cursor) {
        auto& state = states[index];
        const auto& node = state;
        if (!cursor.byte) {
            if (auto hit = state.widths.find(width); hit != state.widths.end()) {
                ++counters.cacheHits;
                return hit->second.get();
            }
        } else if (suffix && suffixWidth == width && suffix->first == node.first &&
                   suffix->resumeBlock == cursor.block && suffix->resumeByte == cursor.byte) {
            ++counters.cacheHits;
            return suffix.get();
        }
        ++counters.measurements;
        auto part = std::make_unique<PreparedBody>();
        part->first = node.first;
        part->limit = node.limit;
        part->resumeBlock = cursor.block;
        part->resumeByte = cursor.byte;
        part->notes = state.notes;
        try {
            const int inner = width - state.left - state.right;
            if (inner < profile.size * 3)
                throw FrameFitError("container too narrow");
            compose_article(view.document(), profile, nullptr, part.get(), {0, 0, inner, height});
            if (state.left || state.right)
                part->boxes.inset(state.left, state.right);
        } catch (const FrameFitError&) {
            ++counters.rejected;
            part.reset();
        }
        if (cursor.byte) {
            suffixWidth = width;
            suffix = std::move(part);
            return suffix.get();
        }
        // Tokens retain logical offsets, so evicted rows can be rebuilt.
        if (state.widths.size() >= 4)
            state.widths.erase(state.widths.begin());
        return state.widths.emplace(width, std::move(part)).first->second.get();
    }

    Cursor locate(const PreparedBody& prepared, size_t end, int width) const {
        const auto [first, index] = *std::prev(prepared.starts.upper_bound(end));
        if (first == end)
            return {index};
        const auto& block = view.document().blocks[index];
        const auto prefix = index == prepared.resumeBlock ? prepared.resumeByte : 0;
        if (is_paragraph(block) && prepared.boxes.source_byte(end))
            return {index, prefix + prepared.boxes.source_byte(end)};
        // Pipe tables have one measured box per source row. Composite groups
        // and note continuations may have width-dependent internal breaks.
        if (block.role == Role::tableHead && block.component.command.empty() &&
            !block.appearance.resolved(profile.target).floating)
            return {index, 0, end - first};
        return {index, prefix, end - first, width};
    }
};

flow::LayoutObject::LayoutObject(const LogicalView& view,
                                 Target target,
                                 std::optional<size_t> block,
                                 int size,
                                 int maxHeight,
                                 std::span<const Container> containers)
    : impl(std::make_unique<Impl>(view)) {
    if (!view.original() || size < 6 || size > 48)
        throw std::invalid_argument("expected original view and size of 6..48 pt");
    impl->profile = resolve(view.document(), target);
    impl->height = maxHeight ? maxHeight : target.height;
    if (impl->height < size * 3 || impl->height > target.height)
        throw std::invalid_argument("invalid fresh frame height");
    if (block) {
        const auto& b = view.document().blocks.at(*block);
        if (b.component.panelIndex > 1 || b.role == Role::tableRow || b.role == Role::footnote ||
            b.component.command == "geometry" || b.component.command == "restoregeometry")
            throw std::invalid_argument("select the owning layout object");
        impl->cursors.front().block = *block;
    }

    impl->profile.columns = 1;
    impl->profile.margin = 0;
    impl->profile.size = size;
    impl->build_tree(block);
    impl->nest(containers);
    impl->containers.assign(containers.begin(), containers.end());
}

const flow::LayoutNode& flow::LayoutObject::tree() const& {
    return impl->root;
}

flow::LayoutStats flow::LayoutObject::stats() const {
    return impl->counters;
}

flow::LayoutObject::~LayoutObject() = default;
flow::LayoutObject::LayoutObject(LayoutObject&&) noexcept = default;
flow::LayoutObject& flow::LayoutObject::operator=(LayoutObject&&) noexcept = default;

flow::BreakToken flow::LayoutObject::token(size_t id) const {
    const auto& c = impl->cursors.at(id);
    BreakToken result;
    result.owner = impl->owner;
    result.checkpoint = id;
    result.source = {c.block, c.byte};
    result.row = c.row;
    auto* node = &impl->root;
    while (node->kind == NodeKind::root || node->kind == NodeKind::container) {
        auto child = std::ranges::partition_point(
            node->children, [&](const auto& item) { return item.limit <= c.block; });
        if (child == node->children.end())
            break;
        result.indices.push_back(child - node->children.begin());
        node = &*child;
    }
    return result;
}

flow::Measurement flow::LayoutObject::fit(Constraints constraints,
                                          const BreakToken& from,
                                          std::vector<Line>* output,
                                          std::vector<FragmentBand>* bands,
                                          std::vector<LineOrigin>* origins) {
    if ((from.owner || from.checkpoint) && from.owner != impl->owner)
        throw std::invalid_argument("break token belongs to another layout object");
    const auto r = constraints.available;
    const auto target = impl->profile.target;
    if (r.width < 1 || r.height < 1 || r.height > impl->height || r.x < 0 || r.y < 0 ||
        r.x > target.width - r.width || r.y > target.height - r.height)
        throw std::invalid_argument("invalid available rectangle");
    auto place = [&](Rect rect, const BreakToken& cursor) {
        const auto first = output ? output->size() : 0;
        auto result = fit_rect(
            {rect, constraints.relaxKeeps, {}, constraints.stopBefore}, cursor, output, origins);
        if (bands && result.height) {
            rect.height = result.height;
            bands->push_back({rect, first, output->size()});
        }
        return result;
    };
    if (constraints.exclusions.empty())
        return place(r, from);
    RegionCursor area({r, {constraints.exclusions.begin(), constraints.exclusions.end()}});
    if (from.checkpoint && from.position().occurrence == impl->root.limit)
        return {SplitStatus::complete, from, 0};
    const int bottom = r.y + r.height;
    std::vector<int> edges;
    for (const auto& obstacle : constraints.exclusions) {
        if (obstacle.x >= r.x + r.width || obstacle.x + obstacle.width <= r.x ||
            obstacle.y >= bottom || obstacle.y + obstacle.height <= r.y)
            continue;
        if (obstacle.y > r.y)
            edges.push_back(obstacle.y);
        if (obstacle.y + obstacle.height < bottom)
            edges.push_back(obstacle.y + obstacle.height);
    }
    // Coalesce dense contour strips. Each trial uses the union of obstacles
    // over its entire height, even when a tall object needs several bands.
    std::ranges::sort(edges);
    std::vector<int> cuts{r.y};
    edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
    for (size_t k = 0; k < edges.size(); ++k) {
        const int edge = edges[k];
        if (!k || k + 1 == edges.size() || edge - edges[k - 1] >= impl->profile.size ||
            edges[k + 1] - edge >= impl->profile.size ||
            edge - cuts.back() >= impl->profile.size * 3)
            cuts.push_back(edge);
    }
    cuts.push_back(bottom);
    Measurement result{SplitStatus::no_fit, from, 0};
    for (size_t i = 0; i + 1 < cuts.size();) {
        size_t j = i + 1;
        for (;;) {
            const auto slot = area.band(cuts[i], cuts[j] - cuts[i]);
            if (slot.width < impl->profile.size * 3) {
                ++i;
                break;
            }
            auto trial = place(slot, result.next);
            if (trial.status != SplitStatus::no_fit) {
                if (!trial.height && trial.status == SplitStatus::complete)
                    return trial;
                trial.height += slot.y - r.y;
                result = std::move(trial);
                if (result.forced || result.status == SplitStatus::complete)
                    return result;
                i = j;
                break;
            }
            if (j + 1 == cuts.size()) {
                ++i;
                break;
            }
            j = std::min(cuts.size() - 1, j + (j - i < 8 ? 1 : j - i));
        }
    }
    return result;
}

flow::Measurement flow::LayoutObject::fit_rect(Constraints constraints,
                                               const BreakToken& from,
                                               std::vector<Line>* output,
                                               std::vector<LineOrigin>* origins) {
    const auto r = constraints.available;
    const auto start = from.checkpoint;
    const auto cursor = impl->cursors.at(start);
    const auto& tree = impl->root;
    if (start && cursor.block == tree.limit)
        return {SplitStatus::complete, from, 0};
    const Measurement miss{SplitStatus::no_fit, from, 0};
    if (r.width < impl->profile.size * 3 || (cursor.pinnedWidth && cursor.pinnedWidth != r.width))
        return miss;

    struct Segment {
        size_t at, local, block;
        const PreparedBody* part;
        bool paused = false;
    };

    std::vector<Segment> segments;
    VBox body;
    int remaining = r.height;
    // Follow the saved container path, then advance through the same groups
    // in reading order. Container exits restore the next group's own insets.
    const auto* resume = &tree;
    for (auto index : from.path())
        resume = &resume->children.at(index);
    auto node = impl->states.begin() + resume->groupIndex;
    for (; node != impl->states.end() && remaining >= 0; ++node) {
        // Overflow and forced-break lookahead affect the preceding frame.
        impl->through = std::max(impl->through, node->limit);
        const size_t index = node - impl->states.begin();
        const bool pause = constraints.stopBefore && node->first >= *constraints.stopBefore;
        const int boundary = std::max(node->boundary, int(pause));
        const bool initial = node->first <= cursor.block;
        const auto* part =
            body.size() && boundary
                ? nullptr
                : impl->measure(index,
                                r.width,
                                initial && cursor.cachedWidth != r.width ? cursor : Impl::Cursor{});
        if (!part) {
            if (!body.size())
                return miss;
            // An unplaceable successor participates in keep/backtracking
            // decisions but cannot consume any space in this frame.
            segments.push_back({body.size(), 0, node->first, nullptr, pause && !node->boundary});
            body.request_break(boundary);
            body.append(Box{{}, r.height + 1, 0, false});
            break;
        }
        if (!part->boxes.size())
            continue;
        size_t local = 0;
        if (initial && cursor.cachedWidth == r.width) {
            local = cursor.cachedRow;
        } else if (initial && start) {
            auto pos = std::ranges::find(
                part->starts, cursor.block, [](const auto& entry) { return entry.second; });
            if (pos != part->starts.end())
                local = pos->first + cursor.row;
            else if (cursor.block != node->first)
                return miss;
        }
        segments.push_back({body.size(), local, node->first, part});
        body.append_window(part->boxes, local, remaining, boundary);
    }
    const size_t first = 0;
    const auto end = body.fit(first, r.height, constraints.relaxKeeps && r.height == impl->height);
    if (!end && body.size())
        return miss;
    std::vector<PlacedRow> placed;
    std::vector<Line> empty;
    int height = 0;
    if (end != first)
        height = body.place(output ? *output : empty,
                            first,
                            end,
                            r.x,
                            r.y,
                            r.y + r.height,
                            r.width,
                            nullptr,
                            output != nullptr,
                            origins ? &placed : nullptr) -
                 r.y;
    for (const auto& mark : placed) {
        const auto& segment =
            *std::prev(std::ranges::upper_bound(segments, mark.row, {}, &Segment::at));
        const auto& part = *segment.part;
        const size_t row = segment.local + mark.row - segment.at;
        const auto [firstRow, group] = *std::prev(part.starts.upper_bound(row));
        const auto& blocks = impl->view.document().blocks;
        size_t occurrence = group;
        if (!mark.auxiliary && blocks[group].role == Role::tableHead &&
            blocks[group].component.command.empty() && group + row - firstRow < part.limit)
            occurrence += row - firstRow;
        size_t begin = 0, limit = blocks[occurrence].text.size();
        if (is_paragraph(blocks[group]) && !mark.auxiliary) {
            const size_t prefix = part.resumeBlock == group ? part.resumeByte : 0;
            begin = prefix + part.boxes.source_byte(row);
            for (auto next = row + 1; next < part.boxes.size() && !part.starts.contains(next);
                 ++next) {
                if (auto byte = part.boxes.source_byte(next)) {
                    limit = prefix + byte;
                    break;
                }
            }
        }
        origins->resize(
            mark.limit,
            LineOrigin{occurrence, begin, limit, mark.top, mark.bottom, mark.auxiliary});
    }
    if (end < body.size()) {
        const auto& segment = *std::prev(std::ranges::upper_bound(segments, end, {}, &Segment::at));
        const auto local = segment.local + end - segment.at;
        auto next = segment.part ? impl->locate(*segment.part, local, r.width)
                                 : Impl::Cursor{segment.block};
        if (segment.part && !segment.part->resumeByte) {
            next.cachedWidth = r.width;
            next.cachedRow = local;
        }
        return {body.page_start(end) ? SplitStatus::next_page : SplitStatus::next_region,
                token(impl->checkpoint(next)),
                height,
                body.forced_start(end),
                segment.paused};
    }
    return {SplitStatus::complete, token(impl->checkpoint({tree.limit})), height};
}

flow::Measurement flow::LayoutObject::measure(Constraints space, const BreakToken& from) {
    return fit(space, from, nullptr);
}

flow::LayoutFragment flow::LayoutObject::layout(Constraints space, const BreakToken& from) {
    LayoutFragment fragment{};
    fragment.result = fit(space, from, &fragment.lines, &fragment.bands, &fragment.origins);
    fragment.begin = from.owner ? from : token(0);
    fragment.bounds = space.available;
    fragment.bounds.height = fragment.result.height;
    return fragment;
}

struct flow::MeasuredFlow::Impl {
    std::vector<Region> frames;
    LayoutObject root;

    Impl(const LogicalView& view, Target target, int size, int height)
        : root(view, target, {}, size, height) {}
};

flow::MeasuredFlow::MeasuredFlow(const LogicalView& view,
                                 Target target,
                                 std::span<const Region> frames,
                                 int size) {
    resolve(view.document(), target);
    if (frames.empty() || size < 6 || size > 48)
        throw std::invalid_argument("expected frames and size of 6..48 pt");
    int height = 0;
    for (const auto& frame : frames) {
        const auto r = frame.bounds;
        if (r.width < size * 3 || r.height <= 0 || r.x < 0 || r.y < 0 ||
            r.x > target.width - r.width || r.y > target.height - r.height)
            throw std::invalid_argument("expected rectangles inside target");
        if (!frame.exclusions.empty())
            (void)RegionCursor(frame);
        height = std::max(height, r.height);
    }
    impl = std::make_unique<Impl>(view, target, size, height);
    for (const auto& frame : frames)
        impl->frames.push_back(frame);
}

flow::MeasuredFlow::~MeasuredFlow() = default;

flow::Slice flow::MeasuredFlow::split(size_t start, size_t region) {
    const auto& area = impl->frames.at(region);
    auto fragment = impl->root.layout({area.bounds, true, area.exclusions}, impl->root.token(start));
    return {fragment.result.next.checkpoint, fragment.result.status, std::move(fragment.lines)};
}

Layout flow::MeasuredFlow::paginate() {
    return impl->root.paginate({impl->root.impl->height, [&](size_t, Position) {
        return impl->frames;
    }});
}

void flow::LayoutObject::revise(const LogicalView& view) {
    if (!impl->whole)
        throw std::invalid_argument("revise requires a whole view");
    LayoutObject fresh(
        view, impl->profile.target, {}, impl->profile.size, impl->height, impl->containers);
    auto& old = *impl;
    auto& next = *fresh.impl;
    const auto& a = old.view.document();
    const auto& b = next.view.document();
    if (a.article != b.article || a.fonts != b.fonts || old.profile != next.profile ||
        (a.article && a.blocks.front().appearance != b.blocks.front().appearance)) {
        impl.swap(fresh.impl);
        return;
    }
    // Only exact, structurally equal measurements are transferable. Dirty
    // ranges include the complete owning group, even for an edited footnote.
    std::vector<size_t> dirty(a.blocks.size() + 1, 1);
    dirty[0] = 0;
    auto previous = old.states.begin();
    for (auto& state : next.states) {
        while (previous != old.states.end() && previous->first < state.first)
            ++previous;
        if (previous == old.states.end())
            break;
        auto& source = *previous;
        if (source.first != state.first || source.limit != state.limit ||
            source.left != state.left || source.right != state.right ||
            source.boundary != state.boundary || source.notes.size() != state.notes.size())
            continue;
        if (!std::equal(a.blocks.begin() + state.first,
                        a.blocks.begin() + state.limit,
                        b.blocks.begin() + state.first))
            continue;
        if (!std::ranges::equal(source.notes, state.notes, [](const auto& x, const auto& y) {
                return x.first == y.first && *x.second == *y.second;
            }))
            continue;
        std::fill(dirty.begin() + state.first + 1, dirty.begin() + state.limit + 1, 0);
        if (!source.widths.empty()) {
            ++next.counters.transferredGroups;
            state.widths = std::move(source.widths);
        }
    }
    std::partial_sum(dirty.begin(), dirty.end(), dirty.begin());
    next.plans = std::move(old.plans);
    for (auto& plan : next.plans) {
        if (!plan.valid)
            continue;
        const bool reachesEnd =
            plan.status == SplitStatus::complete || plan.through == a.blocks.size();
        if ((reachesEnd && a.blocks.size() != b.blocks.size()) || plan.through > b.blocks.size() ||
            plan.input.block > plan.through || dirty[plan.through] != dirty[plan.input.block]) {
            plan.valid = false;
            plan.lines.clear();
        }
    }
    impl.swap(fresh.impl);
}

Layout flow::LayoutObject::paginate(const RegionProvider& provider) {
    return paginate_impl(provider, false);
}

Layout flow::LayoutObject::reflow(const RegionProvider& provider) {
    return paginate_impl(provider, true);
}

Layout flow::LayoutObject::paginate_impl(const RegionProvider& provider, bool retain) {
    if (!impl->whole || provider.maxHeight != impl->height)
        throw std::invalid_argument("expected whole view and matching fresh frame height");
    Layout out = article_base(impl->view.document(), impl->profile);
    auto cursor = start();
    auto& stats = impl->counters;
    stats.reusedFrames = stats.computedFrames = 0;
    std::vector<Impl::FramePlan> plans;
    schedule(
        out,
        provider,
        true,
        impl->profile.size,
        [&] { return cursor.position(); },
        [&](const Region& region, std::vector<Line>& lines) {
            const auto input = impl->cursors[cursor.checkpoint];
            if (retain && plans.size() < impl->plans.size()) {
                auto& plan = impl->plans[plans.size()];
                if (plan.valid && input == plan.input && region.bounds == plan.region.bounds &&
                    region.exclusions == plan.region.exclusions) {
                    lines.insert(lines.end(), plan.lines.begin(), plan.lines.end());
                    if (plan.status != SplitStatus::no_fit)
                        cursor = token(impl->checkpoint(plan.output));
                    ++stats.reusedFrames;
                    plans.push_back(std::move(plan));
                    plan.valid = false;
                    return plans.back().status;
                }
            }
            const auto first = lines.size();
            impl->through = input.block;
            auto result = fit({region.bounds, true, region.exclusions}, cursor, &lines);
            cursor = result.next;
            ++stats.computedFrames;
            if (retain) {
                plans.push_back({input,
                                 impl->cursors[cursor.checkpoint],
                                 region,
                                 impl->through,
                                 result.status,
                                 {lines.begin() + first, lines.end()}});
            }
            return result.status;
        });
    if (retain)
        impl->plans = std::move(plans);
    bind_reference_returns(out);
    embed_labels(out);
    return out;
}

void flow::finish_story(Layout& layout) {
    bind_reference_returns(layout);
    embed_labels(layout);
}

struct ArticleSession::Impl {
    Document article;
    std::list<Measurements> caches;
    size_t capacity = 1;
    size_t per_target = 0;

    Measurements& select(Target target) {
        auto hit = std::find_if(caches.begin(), caches.end(), [&](const Measurements& entry) {
            return entry.target == target;
        });
        if (hit != caches.end()) {
            caches.splice(caches.begin(), caches, hit);
        } else {
            if (caches.size() == capacity) {
                caches.pop_back();
            }
            auto& entry = caches.emplace_front();
            entry.target = target;
            entry.budget = per_target;
        }
        return caches.front();
    }
};

ArticleSession::ArticleSession(Document article, size_t budget)
    : ArticleSession(std::move(article), budget, 1) {}

ArticleSession::ArticleSession(Document article, size_t budget, size_t target_capacity)
    : impl(std::make_unique<Impl>()) {
    if (!target_capacity) {
        throw std::invalid_argument("expected a positive target capacity");
    }
    validate(article);
    if (!article.article) {
        throw std::invalid_argument("expected compiled article");
    }
    impl->article = std::move(article);
    impl->capacity = target_capacity;
    impl->per_target = budget / target_capacity;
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
    if (block == paragraph) {
        return;
    }
    std::swap(block, paragraph);
    try {
        validate(impl->article);
    } catch (...) {
        std::swap(block, paragraph);
        throw;
    }
    for (auto& cache : impl->caches) {
        cache.erase(index);
    }
}

void ArticleSession::clear_cache() {
    impl->caches.clear();
}

void ArticleSession::update_document(Document article) {
    validate(article);
    if (!article.article) {
        throw std::invalid_argument("expected compiled article");
    }
    const auto& before = impl->article.blocks;
    const auto& after = article.blocks;
    if (impl->article.fonts != article.fonts) {
        clear_cache();
    } else {
        // Match the shifted suffix first, then independent edits at fixed indices.
        size_t left = before.size();
        size_t right = after.size();
        while (left && right && before[left - 1] == after[right - 1]) {
            --left;
            --right;
        }
        for (auto& cache : impl->caches) {
            if (left == right) {
                // No index shift. Leave the unchanged suffix in place.
                auto it = cache.entries.begin();
                while (it != cache.entries.end() && it->first < left) {
                    const auto index = it->first;
                    ++it;
                    if (before[index] != after[index]) {
                        cache.erase(index);
                    }
                }
                continue;
            }
            decltype(cache.entries) kept;
            while (!cache.entries.empty()) {
                auto node = cache.entries.extract(cache.entries.begin());
                const auto index = node.key();
                if (index >= left) {
                    node.key() = right + (index - left);
                } else if (index >= right || before[index] != after[index]) {
                    cache.retained -= node.mapped().bytes;
                    continue;
                }
                kept.insert(kept.end(), std::move(node));
            }
            cache.entries.swap(kept);
        }
    }
    impl->article = std::move(article);
}

Layout ArticleSession::reflow(Target target) {
    const auto profile = resolve(impl->article, target);
    auto& cache = impl->select(target);
    cache.reused = 0;
    cache.pagination.begin(cache.budget / 4);
    auto result = compose_article(impl->article, profile, &cache);
    auto& plans = cache.pagination.sections;
    plans.erase(plans.lower_bound(cache.pagination.next), plans.end());
    return result;
}

size_t ArticleSession::reused_page_plans() const {
    return impl->caches.empty() ? 0 : impl->caches.front().pagination.reused;
}

size_t ArticleSession::computed_page_plans() const {
    return impl->caches.empty() ? 0 : impl->caches.front().pagination.computed;
}

size_t ArticleSession::reused_paragraphs() const {
    return impl->caches.empty() ? 0 : impl->caches.front().reused;
}
} // namespace typiset
