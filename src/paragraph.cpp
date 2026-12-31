#include "paragraph.hpp"
#include "utf8.hpp"
#include "unicode_wrap.hpp"
#include "hyphen.hpp"
#include "line_break.hpp"
#include <cmath>
#include <numeric>

namespace typiset::flow {
static std::vector<Box> display_equation(const Block& b, int width, int base, int size, Face face) {
    std::vector<Box> rows;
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
        line.runs.push_back(
            {left - scale * prev.x, scale, f.paths.substr(prev.offset, end.offset - prev.offset)});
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

namespace {
struct LineBreak {
    size_t end;
    bool insert;
};

struct LatinMeasure {
    const Block& b;
    const std::vector<unsigned char>& marks;
    int size;
    bool liga;
    int expand;
    bool kern;
    int track;

    int glyph_advance(size_t pos, size_t planned, const auto& at) const {
        const auto& text = b.text;
        int adv = size * advance(at(pos), text[pos]);
        if (expand > 0) {
            adv = adv * (1000 + expand) / 1000;
        }
        if (liga && pos + 1 < text.size() && text[pos] == 'f' &&
            (text[pos + 1] == 'i' || text[pos + 1] == 'l')) {
            adv = adv * 85 / 100;
        }
        if (kern && pos > 0) {
            const char a = text[pos - 1];
            const char d = text[pos];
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
    }

    LineBreak fit(size_t start,
                  size_t planned,
                  size_t formula_index,
                  int limit,
                  const Glue& glue,
                  const auto& at) const {
        const auto& text = b.text;
        HBox h{limit};
        size_t end = start;
        size_t preferred = start;
        size_t separator = start;
        size_t discretionary = start;
        size_t probe = formula_index;
        while (end < planned) {
            const auto c = text[end];
            if (!marks.empty() && marks[end] && end >= start + 2 && at(end) == at(end - 1) &&
                size * advance(at(end - 1), '-') <= limit - h.used) {
                discretionary = end;
            }
            Atom atom{c == 1     ? std::min(limit, size * b.formulas.at(probe++).width)
                      : c == ' ' ? glue.natural
                                 : glyph_advance(end, planned, at),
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
        return {end, insert};
    }
};
} // namespace

std::vector<Box>
wrap(const Block& b, int width, int base, const Fonts& fonts, bool bold, bool cell) {
    const int ligatures = engine::extra(b.appearance, engine::Extra::ligatures, 0);

    const bool liga = ligatures == 2;
    const bool loose = ligatures == 1;
    const int fontset = engine::extra(b.appearance, engine::Extra::fontset, 0);
    const bool centered = b.appearance.alignment == 2 ||
                          (!b.appearance.alignment &&
                           (b.level == 1 || b.role == Role::author || b.role == Role::affiliation));
    const bool ref = b.role == Role::reference;
    const auto face = fontset == 5                                   ? Face::sans
                      : b.appearance.face                            ? Face(b.appearance.face)
                      : fontset == 2                                 ? Face::bold
                      : fontset == 3                                 ? Face::italic
                      : fontset == 4 || b.appearance.fontFamily == 2 ? Face::mono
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
    if (!b.formulas.empty() && b.formulas.front().display) {
        return display_equation(b, width, base, size, face);
    }
    std::vector<Box> rows;
    const auto& text = b.text;
    const auto [track, protrude, expand, kern, spacing] = engine::text_spacing(b.appearance);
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
    const LatinMeasure measure{b, marks, size, liga, expand, kern != 0, track};
    size_t formula_index = 0;
    size_t link_index = 0;
    for (size_t start = 0; start < text.size();) {
        int inset = start ? hanging : 0;
        if (!start && !centered) {
            inset = std::min(b.appearance.firstIndent, std::max(0, width - 2 * size));
        }
        int limit = (width - inset) * 1000;
        const int space_extra = size * spacing / 10;
        const Glue glue{advance(face, ' ') * size + space_extra, size * 350, size * 60};
        const auto planned =
            b.appearance.whiteSpace || breaks.empty() ? text.size() : breaks.at(rows.size());
        const auto [end, insert] = measure.fit(start, planned, formula_index, limit, glue, at);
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
        size_t probe = formula_index;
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
            used +=
                c == 1 ? std::min(limit, size * b.formulas.at(probe++).width) : glyph(c, cursor);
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
                x +=
                    s[i] == 1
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
                        x += advance(current, s[i]) * size / 1000. * scale +
                             (s[i] == ' ' ? extra : 0) +
                             (track && s[i] != ' ' && i + 1 < source_length ? size * track / 1000.
                                                                            : 0);
                        ++i;
                    }
                    if (track || scale != 1 || expand > 0 || protrude > 0 || kern || liga ||
                        loose || spacing > 0) {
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
                                const char a = s[k - 1];
                                const char d = s[k];
                                if ((a == 'f' && d == 'f') ||
                                    (a == 'A' && (d == 'V' || d == 'W' || d == 'Y')) ||
                                    (a == 'T' && (d == 'o' || d == 'e' || d == 'a')) ||
                                    (a == 'V' && d == 'a') || (a == 'W' && d == 'A')) {
                                    adv -= size * 0.04;
                                }
                            }
                            if (protrude > 0 && k == first) {
                                const double hang = cjk::hang_amount(
                                    static_cast<unsigned char>(s[k]), adv, protrude, true);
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
            rows.back().source_byte = offset;
            paint_inline_line(rows.back(), b, offset, s, size);
            continue;
        }
        rows.push_back({{inset, 0, size, s, face, extra}, height, gap, b.level != 0});
        rows.back().source_byte = offset;
        rows.back().line.links = std::move(areas);
        paint_inline_line(rows.back(), b, offset, s, size);
    }
    paragraph_breaks(rows, b.appearance);
    return rows;
}

std::vector<flow::Box>
reading_lines(const Block& block, int width, int size, const std::vector<FontResource>& fonts) {
    return wrap(block, width, size, fonts);
}

} // namespace typiset::flow
