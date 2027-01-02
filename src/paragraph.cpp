#include "paragraph.hpp"
#include "paragraph_tail.hpp"
#include "utf8.hpp"
#include "unicode_wrap.hpp"
#include "hyphen.hpp"
#include "line_break.hpp"
#include <cmath>
#include <numeric>

namespace typiset::flow {
// Split only a complete rectangular matrix. A determinant, augmented array,
// nested environment or expression containing a matrix must stay atomic.
static std::vector<Formula> matrix_panels(const Formula& f, int available, int size) {
    if (1LL * f.width * size <= 1250LL * available) {
        return {};
    }
    std::string_view body = f.tex;
    std::string open;
    std::string close;
    for (std::string name : {"matrix", "pmatrix", "bmatrix"}) {
        open = "\\begin{" + name + "}";
        close = "\\end{" + name + "}";
        if (body.starts_with(open) && body.ends_with(close)) {
            body.remove_prefix(open.size());
            body.remove_suffix(close.size());
            break;
        }
    }
    if (body.size() == f.tex.size() || body.find("\\begin") != body.npos ||
        body.find("\\end") != body.npos || body.find_first_of("%#") != body.npos) {
        return {};
    }

    std::vector<std::vector<std::string_view>> rows(1);
    size_t start = 0;
    int depth = 0;
    for (size_t i = 0; i <= body.size(); ++i) {
        bool end = i == body.size();
        const char c = end ? '\0' : body[i];
        if (c == '\\' && i + 1 < body.size()) {
            if (body[i + 1] != '\\' || depth) {
                ++i;
                continue;
            }
            if (i + 2 < body.size() && body[i + 2] == '[') {
                return {};
            }
        } else if (c == '{') {
            ++depth;
            continue;
        } else if (c == '}') {
            if (--depth < 0) {
                return {};
            }
            continue;
        } else if (!end && (c != '&' || depth)) {
            continue;
        }
        auto cell = body.substr(start, i - start);
        if (cell.find_first_not_of(" \n\t\r") == cell.npos || rows.back().size() >= 64) {
            return {};
        }
        rows.back().push_back(cell);
        if (c == '\\') {
            ++i;
            rows.emplace_back();
        }
        start = i + 1;
    }
    const size_t columns = rows.front().size();
    if (depth || columns < 2 || rows.size() > 32) {
        return {};
    }
    for (const auto& row : rows) {
        if (row.size() != columns) {
            return {};
        }
    }

    // Reduce the panel width until every panel fits at native size. Cap
    // re-rendering and preserve the original outline if no safe cut exists.
    for (size_t groups = 2; groups <= 16 && groups <= columns; ++groups) {
        std::vector<Formula> panels;
        for (size_t i = 0; i < groups; ++i) {
            const size_t first = i * columns / groups;
            const size_t last = (i + 1) * columns / groups;
            std::string tex = open;
            for (size_t r = 0; r < rows.size(); ++r) {
                if (r) {
                    tex += "\\\\";
                }
                for (size_t col = first; col < last; ++col) {
                    if (col != first) {
                        tex += "&";
                    }
                    tex += rows[r][col];
                }
            }
            tex += close + "\\quad\\mathrm{col.}\\," + std::to_string(first + 1);
            if (last > first + 1) {
                tex += "\\!:\\!" + std::to_string(last);
            }
            try {
                auto panel = render_math(tex, {.display = true}).formula;
                if (1LL * panel.width * size > 1000LL * available) {
                    break;
                }
                panels.push_back(std::move(panel));
            } catch (const Error&) {
                return {};
            }
        }
        if (panels.size() == groups) {
            return panels;
        }
    }
    return {};
}

static std::vector<Box> display_equation(const Block& b, int width, int base, int size, Face face) {
    std::vector<Box> rows;
    auto f = b.formulas.front();
    const bool multline = f.tex.find("\\begin{multline}") != std::string::npos;
    auto label = f.number ? "(" + std::to_string(f.number) + ")" : "";
    bool left_tag = false;
    const auto tag = f.tex.rfind(" \\tag{");
    if (tag != std::string::npos && f.tex.ends_with('}')) {
        label = "(" + f.tex.substr(tag + 6, f.tex.size() - tag - 7) + ")";
        f.tex.resize(tag);
        left_tag = f.tex.ends_with(" \\leqno");
        if (left_tag) {
            f.tex.resize(f.tex.size() - 7);
        }
    }
    int label_width = 0;
    for (char c : label) {
        label_width += advance(face, c) * size;
    }
    label_width = (label_width + 999) / 1000;
    int available = width - (label.empty() ? 0 : label_width + size);
    if (available <= 0) {
        throw flow::FrameFitError("no room for equation number");
    }
    const bool separate = !label.empty() && f.width * 1LL * size > available * 1000LL;
    if (separate) {
        available = width;
    }
    const double label_x = left_tag ? 0 : width - label_width;
    auto place_label = [&](Box& row, int ascent, int descent) {
        if (label.empty()) {
            return;
        }
        // Use an independent baseline for tall matrices and for tags below
        // a full-width display. Keep both in the same indivisible box.
        if (separate || ascent + descent > 2 * size) {
            row.line.y = row.rise + size;
            int y = row.line.y + (descent - ascent) / 2 + size / 3;
            if (separate) {
                y = row.height + size;
                row.height += size + size / 3;
            }
            Line mark{0, y, size, "", face};
            mark.runs.push_back({label_x, 0, label});
            row.children.push_back(std::move(row.line));
            row.children.push_back(std::move(mark));
        } else {
            row.line.runs.push_back({label_x, 0, label});
        }
    };
    if (multline) {
        f = render_math(f.tex, {.display = true, .column_width = available, .font_size = size})
                .formula;
    }
    auto panels = matrix_panels(f, available, size);
    if (!panels.empty()) {
        for (size_t i = 0; i < panels.size(); ++i) {
            const auto& panel = panels[i];
            const double scale = size / 1000.;
            const int rise = std::max(size, int(std::ceil(panel.ascent * scale))) +
                             (i || b.appearance.padding.top < 0 ? size / 4 : 0);
            const bool last = i + 1 == panels.size();
            const int bottom = std::max(size / 4, int(std::ceil(panel.descent * scale))) +
                               (!last || b.appearance.padding.bottom < 0 ? size / 4 : 0);
            Line line{0, 0, size, "", face};
            line.runs.push_back(
                {(available - panel.width * scale) / 2, scale, std::move(panels[i].paths)});
            if (!i) {
                line.runs.back().math_source = b.formulas.front().tex;
                line.runs.back().math_width = panel.width * scale;
            }
            rows.push_back({std::move(line), rise + bottom, i ? 0 : base / 2, false, rise - size});
            if (last) {
                place_label(rows.back(), rise, bottom);
            }
        }
        return rows;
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
        if (left_tag && !separate) {
            left = multline ? width - available : width - scale * span - centered;
        }
        line.runs.push_back(
            {left - scale * prev.x, scale, f.paths.substr(prev.offset, end.offset - prev.offset)});
        if (i == 1) {
            line.runs.back().math_source = b.formulas.front().tex;
            line.runs.back().math_width = scale * span;
        }
        // Explicit outer padding is applied by apply_block_spacing.
        // Preserve the default clearance at internal line breaks.
        const int top = i == 1 && b.appearance.padding.top >= 0 ? 0 : size / 4;
        const int bottom = i + 1 == cuts.size() && b.appearance.padding.bottom >= 0 ? 0 : size / 4;
        // Share surplus lower clearance with a crowded top, without moving
        // low ink closer to the preceding text.
        // Keep explicit padding, equation numbers and split baselines intact.
        const int extra_up = std::max(0, size - up);
        const int extra_down = std::max(0, size / 4 - down);
        const int shift = cuts.size() == 2 && label.empty() && b.appearance.padding.top < 0 &&
                                  b.appearance.padding.bottom < 0
                              ? std::max(0, extra_down - extra_up) / 2
                              : 0;
        const int rise = std::max(size, up) + top;
        rows.push_back({std::move(line),
                        rise + std::max(down, size / 4) + bottom,
                        i == 1 ? base / 2 : 0,
                        i + 1 < cuts.size(),
                        rise + shift - size});
        if (i + 1 == cuts.size()) {
            place_label(rows.back(), up, down);
        }
    }
    return rows;
}

namespace {
struct LineBreak {
    size_t end;
    bool insert;
};

constexpr bool kern_pair(char left, char right) {
    return (left == 'f' && right == 'f') ||
           (left == 'A' && (right == 'V' || right == 'W' || right == 'Y')) ||
           (left == 'T' && (right == 'o' || right == 'e' || right == 'a')) ||
           (left == 'V' && right == 'a') || (left == 'W' && right == 'A');
}

constexpr bool ligature_pair(char left, char right) {
    return left == 'f' && (right == 'i' || right == 'l');
}

struct LatinMeasure {
    const Block& b;
    const std::vector<unsigned char>& marks;
    int size;
    bool liga;
    int expand;
    bool kern;
    int track;
    bool loose;
    int protrude;
    int spacing;

    std::vector<LinkArea> link_areas(std::string_view s,
                                     size_t offset,
                                     size_t& link_index,
                                     size_t formula_index,
                                     int limit,
                                     double scale,
                                     double extra,
                                     const auto& at)
        const { // Intersect ordered spans with this line. Count the same glyph advances,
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
        return areas;
    }

    void paint_letters(Line& line,
                       std::string_view s,
                       Face current,
                       size_t first,
                       size_t i,
                       double origin,
                       double scale,
                       double extra) const {
        double pen = origin;
        for (size_t k = first; k < i; ++k) {
            line.runs.push_back({pen, 0, std::string(1, s[k]), int(current)});
            double adv = advance(current, s[k]) * size / 1000. * scale;
            if (expand > 0) {
                adv *= (1000.0 + expand) / 1000.0;
            }
            if (k + 1 < s.size() && ligature_pair(s[k], s[k + 1])) {
                if (liga) {
                    adv *= 0.85;
                } else if (loose) {
                    adv *= 1.18;
                }
            }
            if (kern && k > first && kern_pair(s[k - 1], s[k])) {
                adv -= size * 0.04;
            }
            if (protrude > 0 && k == first) {
                const double hang =
                    cjk::hang_amount(static_cast<unsigned char>(s[k]), adv, protrude, true);
                line.runs.back().offset -= hang;
            }
            pen += adv + (s[k] == ' ' ? extra + spacing / 10.0 : 0) +
                   (track && s[k] != ' ' && k + 1 < i ? size * track / 1000. : 0);
        }
    }

    int glyph_advance(char c, size_t pos, Face face, bool tracked) const {
        const auto& text = b.text;
        int adv = size * advance(face, c);
        if (expand > 0) {
            adv = adv * (1000 + expand) / 1000;
        }
        if (liga && pos + 1 < text.size() && ligature_pair(c, text[pos + 1])) {
            adv = adv * 85 / 100;
        }
        if (kern && pos && kern_pair(text[pos - 1], c)) {
            adv -= size * 40;
        }
        if (tracked) {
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
                                 : glyph_advance(c, end, at(end), end + 1 < planned),
                      c == ' '};
            if (end > start) {
                atom.advance += b.appearance.font.letter_spacing;
            }
            if (!h.append(atom)) {
                break;
            }
            if (atom.space) {
                if (b.role != Role::reference || !doi_boundary(text, end + 1)) {
                    preferred = end;
                }
            } else if (end + 1 < planned && separator_break(c, text[end + 1]) &&
                       !(separator > start && file_extension(text, end + 1, separator))) {
                separator = end + 1;
            }
            ++end;
        }
        if (end == start) {
            throw flow::FrameFitError("article column too narrow");
        }
        bool insert = false;
        if (b.appearance.paragraph.white_space != WhiteSpace::normal) {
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
    const bool centered = b.appearance.paragraph.alignment == TextAlign::center ||
                          (b.appearance.paragraph.alignment == TextAlign::automatic &&
                           (b.level == 1 || b.role == Role::author || b.role == Role::affiliation));
    const bool ref = b.role == Role::reference;
    const auto face = fontset == 5                                    ? Face::sans
                      : b.appearance.face                             ? Face(b.appearance.face)
                      : fontset == 2                                  ? Face::bold
                      : fontset == 3                                  ? Face::italic
                      : fontset == 4 || b.appearance.font.family == 2 ? Face::mono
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
    const ParagraphTail tail{engine::extra(b.appearance, engine::Extra::min_last_line, -1),
                             b.appearance.paragraph.balance == 2};
    if ((b.appearance.paragraph.balance || tail.minimum > 0) &&
        b.appearance.paragraph.white_space == WhiteSpace::normal) {
        const int indent =
            centered ? 0
                     : std::min(b.appearance.paragraph.first_indent, std::max(0, width - 2 * size));
        size_t formula = 0;
        breaks = balanced_breaks(
            text,
            (width - indent) * 1000,
            (width - hanging) * 1000,
            advance(face, ' ') * size + b.appearance.font.word_spacing,
            [&](size_t i) {
                return text[i] == 1 ? size * b.formulas.at(formula++).width
                                    : size * advance(at(i), text[i]);
            },
            tail.pretty,
            b.appearance.paragraph.hyphens,
            [&](size_t begin, int used) {
                return (tail.pretty || tail.minimum > 0) &&
                       tail.too_short(
                           std::string_view(text).substr(begin), used, (width - hanging) * 1000);
            });
    }
    const auto marks = breaks.empty() ? english::opportunities(b) : std::vector<unsigned char>{};
    const LatinMeasure measure{
        b, marks, size, liga, expand, kern != 0, track, loose, protrude, spacing};
    size_t formula_index = 0;
    size_t link_index = 0;
    for (size_t start = 0; start < text.size();) {
        int inset = start ? hanging : 0;
        if (!start && !centered) {
            inset = std::min(b.appearance.paragraph.first_indent, std::max(0, width - 2 * size));
        }
        int limit = (width - inset) * 1000;
        const int space_extra = size * spacing / 10;
        const Glue glue{advance(face, ' ') * size + space_extra, size * 350, size * 60};
        const auto planned =
            b.appearance.paragraph.white_space != WhiteSpace::normal || breaks.empty()
                ? text.size()
                : breaks.at(rows.size());
        const auto [end, insert] = measure.fit(start, planned, formula_index, limit, glue, at);
        if (end < planned) {
            breaks.clear();
        }
        size_t offset = start;
        auto s = text.substr(start, end - start);
        if (insert) {
            s += '-';
        }
        if (b.appearance.paragraph.white_space != WhiteSpace::pre) {
            while (!s.empty() && s.back() == ' ') {
                s.pop_back();
            }
        }
        start = end;
        if (b.appearance.paragraph.white_space != WhiteSpace::pre) {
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
        for (char c : s) {
            used += c == 1 ? std::min(limit, size * b.formulas.at(probe++).width)
                           : measure.glyph_advance(c, cursor, at(cursor), false);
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
            extra = b.appearance.paragraph.alignment == TextAlign::justify
                        ? double(limit - used) / (1000. * double(spaces))
                        : glue.adjustment(limit - used, static_cast<int>(spaces));
            if (expand > 0) {
                const double cap = size * (bound + 0.35);
                extra = std::clamp(extra, -cap, cap);
            }
        }
        extra += b.appearance.font.word_spacing / 1000.;
        if (centered) {
            inset += (limit - used) / 2000;
        } else if (b.appearance.paragraph.alignment == TextAlign::right) {
            inset += std::max(0, (limit - used) / 1000);
        }
        const bool short_line = start == text.size() && !rows.empty() &&
                                tail.too_short(s,
                                               used * scale + static_cast<double>(spaces) *
                                                                  b.appearance.font.word_spacing,
                                               limit);
        int gap = rows.empty() ? (b.level ? base : base / 2) : 0;
        auto areas =
            measure.link_areas(s, offset, link_index, formula_index, limit, scale, extra, at);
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
                    line.runs.back().math_source = f.tex;
                    line.runs.back().math_width = scale * f.width;
                    x += scale * f.width;
                    if (i + 1 < source_length) {
                        x += b.appearance.font.letter_spacing / 1000.;
                    }
                    fit_inline_math(up,
                                    down,
                                    size,
                                    b.appearance.paragraph.line_height ? height : 0,
                                    f,
                                    scale,
                                    engine::extra(b.appearance, engine::Extra::compact_math, 0));
                    ++i;
                } else if (b.appearance.font.letter_spacing) {
                    auto current = at(offset + i);
                    line.runs.push_back({x, 0, s.substr(i, 1), int(current)});
                    x += advance(current, s[i]) * size / 1000. + (s[i] == ' ' ? extra : 0);
                    if (i + 1 < source_length) {
                        x += b.appearance.font.letter_spacing / 1000.;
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
                        measure.paint_letters(line, s, current, first, i, origin, scale, extra);
                    } else {
                        line.runs.push_back({origin, 0, s.substr(first, i - first), int(current)});
                    }
                }
            }
            if (insert) {
                if (source_length) {
                    x += b.appearance.font.letter_spacing / 1000.;
                }
                line.runs.push_back({x, 0, "-", int(at(end - 1))});
                line.runs.back().discretionary_hyphen = true;
            }
            rows.push_back({std::move(line), up + down, gap, b.level != 0, up - size});
            rows.back().source_byte = offset;
            paint_inline_line(rows.back(), b, offset, s, size);
            (rows.back().children.empty() ? rows.back().line : rows.back().children.front())
                .last_line_too_short = short_line;
            continue;
        }
        rows.push_back({{inset, 0, size, s, face, extra}, height, gap, b.level != 0});
        rows.back().source_byte = offset;
        rows.back().line.links = std::move(areas);
        paint_inline_line(rows.back(), b, offset, s, size);
        (rows.back().children.empty() ? rows.back().line : rows.back().children.front())
            .last_line_too_short = short_line;
    }
    paragraph_breaks(rows, b.appearance);
    return rows;
}

std::vector<flow::Box>
reading_lines(const Block& block, int width, int size, const std::vector<FontResource>& fonts) {
    return wrap(block, width, size, fonts);
}

} // namespace typiset::flow
