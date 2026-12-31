#include <typiset/error.hpp>
#include <type_traits>
#include "document_limits.hpp"
#include "style_properties.hpp"
#include "footnote_calls.hpp"
#include "outline_cache.hpp"
#include "objects.hpp"
#include "pipe_row.hpp"
#include "page_units.hpp"
#include "doi.hpp"
#include "drawing.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <charconv>
#include <set>
#include <sstream>
#include <stdexcept>
#include "document_features.hpp"

namespace typiset {
// Accept only a bounded sequence of numeric outline operations.
static void validate_formula(const Formula& f) {
    auto* cache = OutlineScope::current();
    if (f.display < 0 || f.display > 1 || f.number < 0 || f.number > 100000 ||
        (!f.display && f.number) || f.width <= 0 || f.width > 1000000 || f.ascent < 0 ||
        f.descent < 0 || f.ascent > 100000 || f.descent > 100000 || f.tex.empty() ||
        f.tex.size() > 8192 || f.paths.empty() || f.paths.size() > 8388608) {
        throw Error(ErrorCode::document, "invalid formula metrics or outline");
    }
    if (f.breaks.size() > 8192 || (!f.display && !f.breaks.empty())) {
        throw Error(ErrorCode::document, "invalid math breaks");
    }
    int last_x = 0;
    int last_offset = 0;
    for (auto cut : f.breaks) {
        if (cut.x <= last_x || cut.x >= f.width || cut.offset <= last_offset || cut.offset < 2 ||
            static_cast<size_t>(cut.offset) >= f.paths.size() ||
            f.paths.substr(cut.offset - 2, 2) != "f " || cut.penalty < 0 || cut.penalty > 1000) {
            throw Error(ErrorCode::document, "invalid formula split");
        }
        last_x = cut.x;
        last_offset = cut.offset;
    }
    if (cache && cache->contains(f.paths)) {
        return;
    }
    if (f.paths.find_first_not_of("0123456789-. mlchfrg") != std::string::npos) {
        throw Error(ErrorCode::document, "invalid formula metrics or outline");
    }
    std::istringstream path(f.paths);
    std::string token;
    int args = 0;
    bool open = false;
    while (path >> token) {
        if (token == "m" || token == "l" || token == "c" || token == "h" || token == "f" ||
            token == "rg") {
            int count = token == "c" ? 6 : token == "m" || token == "l" ? 2 : token == "rg" ? 3 : 0;
            if (token != "rg" && (args != count || (!open && token != "m"))) {
                throw Error(ErrorCode::document, "invalid path operator");
            }
            if (token == "rg" && !open && args != 3) {
                throw Error(ErrorCode::document, "invalid path operator");
            }
            if (token == "rg" && args != 3) {
                throw Error(ErrorCode::document, "invalid path operator");
            }
            if (token != "rg") {
                open = token != "f";
            }
            args = 0;
        } else if (token.find('.') != std::string::npos) {
            double v = 0;
            auto [p, ec] = std::from_chars(token.data(), token.data() + token.size(), v);
            if (ec != std::errc{} || p != token.data() + token.size() || v < 0 || v > 1 ||
                ++args > 6) {
                throw Error(ErrorCode::document, "invalid path coordinate");
            }
        } else {
            int v;
            auto [p, ec] = std::from_chars(token.data(), token.data() + token.size(), v);
            if (ec != std::errc{} || p != token.data() + token.size() || v < -2000000 ||
                v > 2000000 || ++args > 6) {
                throw Error(ErrorCode::document, "invalid path coordinate");
            }
        }
    }
    if (open || args || f.paths.back() != 'f') {
        throw Error(ErrorCode::document, "unfinished outline");
    }
    if (cache) {
        cache->remember(f.paths);
    }
}

namespace {
// Keep wire values integral while binding them to typed style members.
struct StyleSlot {
    int (*read)(const Appearance&);
    void (*write)(Appearance&, int);
};

template <auto... Members>
constexpr StyleSlot kField{
    [](const Appearance& style) { return static_cast<int>((style.*....*Members)); },
    [](Appearance& style, int value) {
        auto& member = (style.*....*Members);
        member = static_cast<std::remove_reference_t<decltype(member)>>(value);
    }};

struct PropertySpec {
    CssDeclaration::Property property;
    StyleSlot slot;
    int minimum, maximum, initial;
};

constexpr PropertySpec kPropertySpecs[] = {
    {CssDeclaration::size, kField<&Appearance::size>, 6, 72, 0},
    {CssDeclaration::face, kField<&Appearance::face>, 1, 4, 0},
    {CssDeclaration::inset, kField<&Appearance::inset>, 0, 256, 0},
    {CssDeclaration::color, kField<&Appearance::color>, 0, 0xffffff, -1},
    {CssDeclaration::first_indent,
     kField<&Appearance::paragraph, &ParagraphStyle::first_indent>,
     0,
     100,
     0},
    {CssDeclaration::line_height,
     kField<&Appearance::paragraph, &ParagraphStyle::line_height>,
     0,
     Appearance::kMaxLeading,
     -1},
    {CssDeclaration::margin_top,
     kField<&Appearance::paragraph, &ParagraphStyle::margin_top>,
     0,
     256,
     -1},
    {CssDeclaration::margin_bottom,
     kField<&Appearance::paragraph, &ParagraphStyle::margin_bottom>,
     0,
     256,
     -1},
    {CssDeclaration::balance, kField<&Appearance::paragraph, &ParagraphStyle::balance>, 0, 2, 0},
    {CssDeclaration::alignment,
     kField<&Appearance::paragraph, &ParagraphStyle::alignment>,
     0,
     4,
     0},
    {CssDeclaration::column_span, kField<&Appearance::column_span>, 0, 2, 0},
    {CssDeclaration::folio, kField<&Appearance::folio>, 0, 2, 0},
    {CssDeclaration::section_label, kField<&Appearance::section_label>, 0, 4, 0},
    {CssDeclaration::column_gap, kField<&Appearance::column_gap>, 0, 72, -1},
    {CssDeclaration::break_before, kField<&Appearance::breaks, &BreakStyle::before>, 0, 2, 0},
    {CssDeclaration::break_inside, kField<&Appearance::breaks, &BreakStyle::inside>, 0, 1, 0},
    {CssDeclaration::break_after, kField<&Appearance::breaks, &BreakStyle::after>, 0, 3, 0},
    {CssDeclaration::floating, kField<&Appearance::floating>, 0, 3, 0},
    {CssDeclaration::hyphens, kField<&Appearance::paragraph, &ParagraphStyle::hyphens>, 0, 1, 0},
    {CssDeclaration::running_head, kField<&Appearance::running_head>, 0, 4, 0},
    {CssDeclaration::weight, kField<&Appearance::font, &FontStyle::weight>, 0, 1, -1},
    {CssDeclaration::slant, kField<&Appearance::font, &FontStyle::slant>, 0, 1, -1},
    {CssDeclaration::orphans, kField<&Appearance::breaks, &BreakStyle::orphans>, 1, 255, 2},
    {CssDeclaration::widows, kField<&Appearance::breaks, &BreakStyle::widows>, 1, 255, 2},
    {CssDeclaration::citation_ranges,
     kField<&Appearance::bibliography, &BibliographyStyle::citation_ranges>,
     0,
     2,
     0},
    {CssDeclaration::line_numbers, kField<&Appearance::line_numbers>, 0, 2, 0},
    {CssDeclaration::hanging_indent,
     kField<&Appearance::paragraph, &ParagraphStyle::hanging_indent>,
     0,
     100,
     -1},
    {CssDeclaration::bib_names,
     kField<&Appearance::bibliography, &BibliographyStyle::names>,
     0,
     2,
     0},
    {CssDeclaration::bib_style,
     kField<&Appearance::bibliography, &BibliographyStyle::style>,
     0,
     2,
     0},
    {CssDeclaration::bib_order,
     kField<&Appearance::bibliography, &BibliographyStyle::order>,
     0,
     2,
     0},
    {CssDeclaration::group_keep, kField<&Appearance::group, &GroupStyle::keep>, 0, 2, 0},
    {CssDeclaration::group_before, kField<&Appearance::group, &GroupStyle::before>, 0, 2, 0},
    {CssDeclaration::group_after, kField<&Appearance::group, &GroupStyle::after>, 0, 3, 0},
    {CssDeclaration::caption_gap, kField<&Appearance::caption_gap>, 0, 256, -1},
    {CssDeclaration::panel_columns, kField<&Appearance::panel, &PanelStyle::columns>, 0, 8, 0},
    {CssDeclaration::panel_align, kField<&Appearance::panel, &PanelStyle::alignment>, 0, 3, 0},
    {CssDeclaration::table_row_padding,
     kField<&Appearance::table, &TableStyle::row_padding>,
     0,
     72,
     -1},
    {CssDeclaration::table_rule_gap, kField<&Appearance::table, &TableStyle::rule_gap>, 0, 72, 0},
    {CssDeclaration::panel_weight, kField<&Appearance::panel, &PanelStyle::weight>, 1, 100, 1},
    {CssDeclaration::inset_right, kField<&Appearance::inset_right>, 0, 256, 0},
    {CssDeclaration::padding_left, kField<&Appearance::padding, &Padding::left>, 0, 256, -1},
    {CssDeclaration::padding_right, kField<&Appearance::padding, &Padding::right>, 0, 256, -1},
    {CssDeclaration::padding_top, kField<&Appearance::padding, &Padding::top>, 0, 256, -1},
    {CssDeclaration::padding_bottom, kField<&Appearance::padding, &Padding::bottom>, 0, 256, -1},
    {CssDeclaration::background, kField<&Appearance::background>, 0, 0xffffff, -1},
    {CssDeclaration::decoration, kField<&Appearance::decoration>, 0, 1, 0},
    {CssDeclaration::letter_spacing,
     kField<&Appearance::font, &FontStyle::letter_spacing>,
     0,
     50000,
     0},
    {CssDeclaration::font_family, kField<&Appearance::font, &FontStyle::family>, 0, 3, 0},
    {CssDeclaration::white_space,
     kField<&Appearance::paragraph, &ParagraphStyle::white_space>,
     0,
     2,
     0},
    {CssDeclaration::border_width, kField<&Appearance::border, &BorderStyle::width>, 0, 16, 0},
    {CssDeclaration::border_color,
     kField<&Appearance::border, &BorderStyle::color>,
     0,
     0xffffff,
     -1},
    {CssDeclaration::word_spacing,
     kField<&Appearance::font, &FontStyle::word_spacing>,
     0,
     20000,
     0},

};

struct ExtraSpec {
    engine::Extra property;
    int minimum;
    int maximum;
};

constexpr ExtraSpec kExtraSpecs[] = {
    {engine::Extra::legacy_paper, 0, 9},
    {engine::Extra::protrusion, 0, 1000},
    {engine::Extra::expansion, 0, 40},
    {engine::Extra::tracking, 0, 500},
    {engine::Extra::extra_kern, 0, 1},
    {engine::Extra::ligatures, 0, 2},
    {engine::Extra::locale, 0, 42},
    {engine::Extra::page_color, 0, 0xffffff},
    {engine::Extra::show_frame, 0, 1},
    {engine::Extra::include_head, 0, 1},
    {engine::Extra::include_foot, 0, 1},
    {engine::Extra::margin_par, 0, 144},
    {engine::Extra::opacity, 0, 100},
    {engine::Extra::twoside, 0, 1},
    {engine::Extra::series_step, 0, 100},
    {engine::Extra::figure_height, 0, 2000},
    {engine::Extra::figure_total_height, 0, 2000},
    {engine::Extra::figure_scale, 0, 400},
    {engine::Extra::caption_margin, 0, 256},
    {engine::Extra::caption_align, 0, 4},
    {engine::Extra::fontset, 0, 5},
    {engine::Extra::blend, 0, 1},
    {engine::Extra::mask, 0, 0xffffff},
    {engine::Extra::reverse_notes, 0, 1},
    {engine::Extra::show_crop, 0, 1},
    {engine::Extra::no_margin_par, 0, 1},
    {engine::Extra::microtype, 0, 1},
    {engine::Extra::figure_width, 0, 2000},
    {engine::Extra::figure_height_percent, 0, 100},
    {engine::Extra::caption_style, 0, 3},
    {engine::Extra::figure_origin_align, 1, 3},
    {engine::Extra::caption_font, 0, 3},
    {engine::Extra::author_columns, 1, 12},
    {engine::Extra::author_min_width, 1, 512},
    {engine::Extra::rule_above, 0, 16},
    {engine::Extra::rule_below, 0, 16},
    {engine::Extra::rule_above_gap, 0, 256},
    {engine::Extra::rule_below_gap, 0, 256},
    {engine::Extra::small_caps, 0, 1},
    {engine::Extra::run_in, 0, 2},
    {engine::Extra::number_period, 0, 1},
    {engine::Extra::affiliation_notes, 0, 1},
    {engine::Extra::appendix_after_references, 0, 1},
    {engine::Extra::top_float_limit, 0, 32},
    {engine::Extra::justify_columns, 0, 1},
    {engine::Extra::sequential_columns, 0, 1},
    {engine::Extra::compact_math, 0, 1},
    {engine::Extra::min_last_line, 0, 10000},
    {engine::Extra::min_margin_top, 0, 256},
    {engine::Extra::max_margin_top, 0, 256},
    {engine::Extra::min_margin_bottom, 0, 256},
    {engine::Extra::max_margin_bottom, 0, 256},

};

const ExtraSpec* extra_property(CssDeclaration d) {
    const auto id = static_cast<int>(d.property);
    for (const auto& spec : kExtraSpecs) {
        if (static_cast<int>(spec.property) == id) {
            if (d.value < spec.minimum || d.value > spec.maximum) {
                throw Error(ErrorCode::document, "invalid conditional style");
            }
            return &spec;
        }
    }
    return nullptr;
}

const PropertySpec& checked_property(CssDeclaration d) {
    const auto id = static_cast<unsigned>(d.property);
    if (id == 0 || id > std::size(kPropertySpecs)) {
        throw Error(ErrorCode::document, "invalid conditional style");
    }
    const auto& spec = kPropertySpecs[id - 1];
    if (spec.property != d.property || d.value < spec.minimum || d.value > spec.maximum) {
        throw Error(ErrorCode::document, "invalid conditional style");
    }
    return spec;
}

void checked_declaration(CssDeclaration d) {
    if (!extra_property(d)) {
        checked_property(d);
    }
}
} // namespace

// v14 blocks and v15 XML records have five fixed fields. Store new defaults as
// leading, unrestricted declarations, preserving the order of media overrides.
std::size_t Appearance::wire_rule_count() const {
    auto count = rules.size();
    for (const auto& spec : kPropertySpecs) {
        if (spec.property > CssDeclaration::first_indent && spec.slot.read(*this) != spec.initial) {
            ++count;
        }
    }
    return count;
}

std::vector<StyleRule> Appearance::wire_rules() const {
    std::vector<StyleRule> encoded;
    encoded.reserve(wire_rule_count());
    for (const auto& spec : kPropertySpecs) {
        const int v = spec.slot.read(*this);
        if (spec.property > CssDeclaration::first_indent && v != spec.initial) {
            encoded.push_back({{}, {spec.property, v}});
        }
    }
    encoded.insert(encoded.end(), rules.begin(), rules.end());
    return encoded;
}

void Appearance::append_rule(StyleRule r) {
    if (extra_property(r.declaration)) {
        rules.push_back(r);
        return;
    }
    const auto& spec = checked_property(r.declaration);
    const auto& c = r.condition;
    if (rules.empty() && spec.property > CssDeclaration::first_indent && c.min_width == 0 &&
        c.max_width == 20000 && c.min_height == 0 && c.max_height == 20000 &&
        spec.slot.read(*this) == spec.initial) {
        spec.slot.write(*this, r.declaration.value);
    } else {
        rules.push_back(r);
    }
}

Appearance Appearance::resolved(Target target) const {
    Appearance style = *this;
    style.rules.clear();
    for (const auto& r : rules) {
        if (!r.condition.matches(target)) {
            continue;
        }
        if (extra_property(r.declaration)) {
            bool replaced = false;
            for (auto& existing : style.rules) {
                if (existing.declaration.property == r.declaration.property) {
                    existing.declaration.value = r.declaration.value;
                    replaced = true;
                    break;
                }
            }
            if (!replaced) {
                style.rules.push_back({{}, r.declaration});
            }
            continue;
        }
        checked_property(r.declaration).slot.write(style, r.declaration.value);
    }
    if (style.font.weight >= 0 || style.font.slant >= 0) {
        int bits = style.face ? style.face - 1 : 0;
        if (style.font.weight >= 0) {
            bits = (bits & 2) | style.font.weight;
        }
        if (style.font.slant >= 0) {
            bits = (bits & 1) | (style.font.slant << 1);
        }
        style.face = bits + 1;
        style.font.weight = style.font.slant = -1;
    }
    return style;
}

void Appearance::validate_style() const {
    for (const auto& spec : kPropertySpecs) {
        const int v = spec.slot.read(*this);
        if (v != spec.initial && (v < spec.minimum || v > spec.maximum)) {
            throw Error(ErrorCode::document, "invalid block style");
        }
    }
    if (spans.size() > 65536 || wire_rule_count() > limits::kRulesPerNode) {
        throw Error(ErrorCode::document, "invalid block style");
    }
    for (const auto& r : rules) {
        checked_declaration(r.declaration);
        const auto& c = r.condition;
        if (c.min_width < 0 || c.min_width > c.max_width || c.max_width > 20000 ||
            c.min_height < 0 || c.min_height > c.max_height || c.max_height > 20000) {
            throw Error(ErrorCode::document, "invalid conditional style");
        }
    }
}

static bool valid_tracks(std::string_view spec) {
    while (!spec.empty()) {
        const auto end = spec.find(',');
        auto token = spec.substr(0, end);
        if (token.empty()) {
            return false;
        }
        if (token != "auto" && token != "*") {
            if (token.ends_with('*')) {
                token.remove_suffix(1);
            }
            if (token.empty() || token.size() > 4 || token.front() == '0' ||
                token.find_first_not_of("0123456789") != token.npos) {
                return false;
            }
        }
        if (end == spec.npos) {
            return true;
        }
        spec.remove_prefix(end + 1);
    }
    return false;
}

static std::set<unsigned> validate_fonts(const Document& d) {
    if (d.fonts.size() > limits::kFonts) {
        throw Error(ErrorCode::document, "too many fonts");
    }
    std::set<unsigned> coverage;
    size_t font_bytes = 0;
    for (const auto& f : d.fonts) {
        if ((f.style != 0 && f.style != 2 && f.style != 3 && f.style != 4 && f.style != 5) ||
            f.name.empty() || f.name.size() > 128 ||
            f.name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrs"
                                     "tuvwxyz0123456789-") != f.name.npos ||
            f.data.size() < 12 || !f.data.starts_with(std::string("\0\1\0\0", 4)) ||
            (font_bytes += f.data.size()) > 8388608 || f.glyphs.empty() ||
            f.glyphs.size() > 65534) {
            throw Error(ErrorCode::document, "invalid embedded font or 8 MiB budget exceeded");
        }
        unsigned last = 0;
        for (auto g : f.glyphs) {
            if (g.codepoint <= last || g.codepoint > 0x10ffff ||
                (g.codepoint >= 0xd800 && g.codepoint <= 0xdfff) || !g.gid || g.gid > 65535 ||
                g.advance < 0 || g.advance > 16000) {
                throw Error(ErrorCode::document, "invalid font glyph");
            }
            if (!f.style) {
                coverage.insert(g.codepoint);
            }
            last = g.codepoint;
        }
    }
    return coverage;
}

static void validate_profiles(const Document& d) {
    std::set<std::pair<int, int>> seen;
    for (auto p : d.profiles) {
        auto [w, h] = p.target;
        if (!page_units::valid(w, p.media.width) || !page_units::valid(h, p.media.height) ||
            p.margin < 0 || p.gutter < 0 || p.gutter > 10000 || p.margin > 10000 || p.size < 6 ||
            p.size > 48 || p.columns < 1 || p.columns > 4 || p.column_gap < 0 ||
            p.column_gap > 72 || p.right < -1 || p.right > 10000 || p.bottom < -1 ||
            p.bottom > 10000 || p.left < -1 || p.left > 10000 ||
            (w - p.left_margin() - p.right_margin() - p.gutter - p.column_gap * (p.columns - 1)) /
                    p.columns <
                3 * p.size ||
            h - p.margin - p.bottom_margin() < 3 * p.size || !seen.emplace(w, h).second) {
            throw Error(ErrorCode::document, "invalid or duplicate page profile");
        }
    }
}

static void validate_spans(const Block& b) {
    const auto& c = b.component;
    const auto& a = b.appearance;
    if (std::ranges::any_of(
            a.rules,
            [table = b.role == Role::table_head || b.role == Role::table_row](const StyleRule& r) {
                if (table && (r.declaration.property == CssDeclaration::size ||
                              r.declaration.property == CssDeclaration::color)) {
                    return false;
                }
                switch (r.declaration.property) {
                case CssDeclaration::table_rule_gap:
                case CssDeclaration::table_row_padding:
                case CssDeclaration::panel_weight:
                case CssDeclaration::panel_columns:
                case CssDeclaration::panel_align:
                case CssDeclaration::caption_gap:
                case CssDeclaration::column_span:
                case CssDeclaration::floating:
                case CssDeclaration::group_keep:
                case CssDeclaration::group_before:
                case CssDeclaration::group_after:
                case CssDeclaration::inset_right:
                case CssDeclaration::padding_left:
                case CssDeclaration::padding_right:
                case CssDeclaration::padding_top:
                case CssDeclaration::padding_bottom:
                case CssDeclaration::background:
                case CssDeclaration::decoration:
                case CssDeclaration::letter_spacing:
                case CssDeclaration::font_family:
                case CssDeclaration::white_space:
                case CssDeclaration::border_width:
                case CssDeclaration::border_color:
                case CssDeclaration::word_spacing:
                    return false;
                default:
                    return !extra_property(r.declaration);
                }
            }) &&
        (c.style == NodeStyle::aligned || c.panel_count || b.role == Role::table_head ||
         b.role == Role::table_row || (b.role == Role::figure && !c.command.empty()) ||
         c.style == NodeStyle::drawing)) {
        throw Error(ErrorCode::document, "conditional styles require a text block");
    }
    a.validate_style();
    int prev = 0;
    for (auto span : a.spans) {
        if (span.start < prev || span.end <= span.start || span.end > int(b.text.size()) ||
            span.face < 0 || span.face > 4 || span.color < -1 || span.color > 0xffffff ||
            span.decoration < 0 || span.decoration > 1) {
            throw Error(ErrorCode::document, "invalid inline style");
        }
        prev = span.end;
    }
    if (b.links.size() > 65536 ||
        (!b.links.empty() && (c.style == NodeStyle::code || c.style == NodeStyle::drawing ||
                              (!b.formulas.empty() && b.formulas.front().display)))) {
        throw Error(ErrorCode::document, "invalid link container");
    }
    prev = 0;
    for (const auto& link : b.links) {
        if (link.start < prev || link.end <= link.start || link.end > int(b.text.size()) ||
            link.target.empty() || (link.target.size() > 96 && !reference_url(link.target))) {
            throw Error(ErrorCode::document, "invalid link span");
        }
        if (b.role == Role::table_head || b.role == Role::table_row) {
            const auto label = std::string_view(b.text).substr(link.start, link.end - link.start);
            if (label.find('|') != label.npos || label.front() == ' ' || label.back() == ' ' ||
                label == "^") {
                throw Error(ErrorCode::document, "invalid table cell link");
            }
        }
        prev = link.end;
    }
}

static void validate_block_text(const Block& b, bool detached, const std::set<unsigned>& coverage) {
    const auto& c = b.component;
    const auto& a = b.appearance;
    if (static_cast<size_t>(std::count(b.text.begin(), b.text.end(), '\x01')) !=
        b.formulas.size()) {
        throw Error(ErrorCode::document, "missing formula");
    }
    for (auto& f : b.formulas) {
        if (f.display && ((b.text.size() != 1 && c.style != NodeStyle::aligned) || b.level ||
                          b.role != Role::normal)) {
            throw Error(ErrorCode::document, "misplaced display");
        }
        validate_formula(f);
    }
    const auto validate_text = [&](std::string_view text, bool math) {
        for (size_t i = 0; i < text.size();) {
            auto cp = next_utf8(text, i);
            if ((!math || cp != 1) && ((cp < 32) || (cp >= 127 && cp <= 159))) {
                throw Error(ErrorCode::document, "unsupported control character");
            }
            if (!detached && cp >= 128 && cp != 0x200b && cp != 0xad && !format_control(cp) &&
                !coverage.contains(cp)) {
                throw Error(ErrorCode::document, "missing embedded glyph for Unicode text");
            }
        }
    };
    validate_text(b.text, true);
    validate_text(c.continuation(), false);
    auto boundary = [&](int i) {
        return size_t(i) == b.text.size() || (static_cast<unsigned char>(b.text[i]) & 0xc0) != 0x80;
    };
    for (auto& span : a.spans) {
        if (!boundary(span.start) || !boundary(span.end)) {
            throw Error(ErrorCode::document, "style splits UTF-8");
        }
    }
    for (auto& link : b.links) {
        if (!boundary(link.start) || !boundary(link.end)) {
            throw Error(ErrorCode::document, "link splits UTF-8");
        }
    }
}

static void validate_impl(const Document& d, bool detached) {
    if (d.blocks.empty() || d.blocks.size() > limits::kBlocks ||
        d.profiles.size() > limits::kProfiles) {
        throw Error(ErrorCode::document, "invalid block or profile count");
    }
    const auto coverage = validate_fonts(d);
    validate_profiles(d);
    if (!detached && d.article && d.blocks.front().level != 1) {
        throw Error(ErrorCode::document, "article requires a title");
    }
    std::set<std::string> anchors;
    std::set<std::string> footnotes;
    int pending = 0;
    int group_size = 0;
    size_t total = 0;
    size_t columns = 0;
    size_t pixels = 0;
    bool in_alignment = false;
    size_t rule_count = 0;
    for (auto& b : d.blocks) {
        const auto& c = b.component;
        const auto& a = b.appearance;
        rule_count += a.wire_rule_count();
        if (a.wire_rule_count() > limits::kRulesPerNode || rule_count > limits::kTotalRules) {
            throw Error(ErrorCode::document, "too many style rules");
        }
        const bool pipe_table = b.role == Role::table_head && c.command.empty();
        validate_spans(b);
        if (c.width_percent < 1 || c.width_percent > 100 || c.caption_top < 0 ||
            c.caption_top > 1 || c.panel_index < 0 || c.panel_count < 0 || c.panel_count > 12 ||
            ((c.width_percent != 100 || c.panel_index || c.panel_count || c.caption_top) &&
             (b.role != Role::figure || c.command.empty())) ||
            c.tracks().size() > 97 || c.continuation().size() > 256 ||
            (c.grid.ends_with(';') && c.continuation().empty()) ||
            (!c.grid.empty() &&
             (c.command.empty() ? (!pipe_table || c.grid.size() > 16 ||
                                   c.grid.find_first_not_of("dlcr") != c.grid.npos ||
                                   pipe_count(b.text) != c.grid.size() + 1)
                                : !(b.role == Role::table_head
                                        ? (c.tracks().empty() || valid_tracks(c.tracks()))
                                        : b.role == Role::table_row &&
                                              (c.grid == "rule" || c.grid == "labels" ||
                                               c.grid == "span" || c.grid == "span-rule"))))) {
            throw Error(ErrorCode::document, "invalid layout constraints");
        }
        if (!detached && (c.panel_count || pending)) {
            if (!pending) {
                group_size = c.panel_count;
            }
            if (group_size < 2 || group_size != c.panel_count || c.panel_index != pending + 1) {
                throw Error(ErrorCode::document, "invalid panel sequence");
            }
            if (++pending == group_size) {
                pending = 0;
            }
        } else if (!detached && c.panel_index) {
            throw Error(ErrorCode::document, "unexpected panel index");
        }
        constexpr auto anchor_chars =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:-";
        constexpr auto bib_chars =
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:+-";
        const bool bib_anchor = b.role == Role::reference && c.anchor.starts_with("bib:");
        if (c.command.size() > 97 ||
            c.command.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-.") !=
                c.command.npos ||
            c.anchor.size() > 96 ||
            c.anchor.find_first_not_of(bib_anchor ? bib_chars : anchor_chars) != c.anchor.npos ||
            (!c.anchor.empty() && !anchors.insert(c.anchor).second) || c.indent < 0 ||
            c.indent > 8 || unsigned(c.style) > 7 ||
            (c.command.empty()
                 ? (c.indent || c.style != NodeStyle::text)
                 : (b.level || (b.role != Role::normal && b.role != Role::table_head &&
                                b.role != Role::table_row && b.role != Role::figure)))) {
            throw Error(ErrorCode::document, "invalid component");
        }
        if (c.style == NodeStyle::aligned) {
            const bool single = b.text == "\x01" && b.formulas.size() == 1 &&
                                (c.indent || detached || in_alignment);
            const bool pair = b.text == "\x01\x01" && b.formulas.size() == 2 &&
                              b.formulas.front().display && !b.formulas.front().number;
            if ((!single && !pair) || !b.formulas.back().display ||
                (!b.formulas.back().number && !c.anchor.empty()) || c.indent > 1 ||
                !a.spans.empty()) {
                throw Error(ErrorCode::document, "invalid aligned equation");
            }
        }
        in_alignment = c.style == NodeStyle::aligned;
        if (c.style == NodeStyle::code && (b.role != Role::normal || !b.formulas.empty())) {
            throw Error(ErrorCode::document, "invalid code block");
        }
        if (c.style == NodeStyle::drawing) {
            if (b.role != Role::normal || !b.formulas.empty() || !a.spans.empty()) {
                throw Error(ErrorCode::document, "invalid drawing data");
            }
            (void)Drawing(b.text);
        }
        if (b.role == Role::footnote) {
            if (!d.article || !c.anchor.starts_with("fn:") || c.anchor.size() <= 3) {
                throw Error(ErrorCode::document, "invalid footnote destination");
            }
            footnotes.insert(c.anchor);
        }
        if (static_cast<unsigned>(b.role) > static_cast<unsigned>(Role::footnote) ||
            (b.role != Role::normal && ((!d.article && b.role < Role::table_head) || b.level))) {
            throw Error(ErrorCode::document, "invalid role");
        }
        if (b.role == Role::table_head || b.role == Role::table_row) {
            size_t n = c.command.empty() ? pipe_count(b.text)
                                         : std::count(b.text.begin(), b.text.end(), '|');
            if (n < 3 || n > 17 || b.text.front() != '|' || b.text.back() != '|' ||
                (!detached && b.role == Role::table_row && columns != n)) {
                throw Error(ErrorCode::document, "invalid table row");
            }
            if (!detached && c.grid == "labels") {
                const auto i = static_cast<size_t>(&b - d.blocks.data());
                if (!i || i + 1 >= d.blocks.size() || d.blocks[i - 1].role != Role::table_head ||
                    d.blocks[i + 1].role != Role::table_row ||
                    d.blocks[i - 1].component.command != c.command ||
                    d.blocks[i + 1].component.command != c.command) {
                    throw Error(ErrorCode::document, "invalid grouped table header");
                }
            }
            columns = n;
        } else {
            columns = 0;
        }
        const auto& im = b.image;
        if (b.role == Role::figure) {
            if (im.width <= 0 || im.height <= 0 || im.width > 8192 || im.height > 8192 ||
                im.rgb.size() != 3ULL * im.width * im.height || im.rgb.size() > 8388608 ||
                (pixels += im.rgb.size()) > 192 * 1024 * 1024) {
                throw Error(ErrorCode::document, "invalid image dimensions");
            }
        } else if (c.style == NodeStyle::drawing) {
            if (!im.rgb.empty()) {
                if (im.width <= 0 || im.height <= 0 || im.width > 8192 || im.height > 8192 ||
                    im.rgb.size() != 3ULL * im.width * im.height || im.rgb.size() > 8388608 ||
                    (pixels += im.rgb.size()) > 192 * 1024 * 1024) {
                    throw Error(ErrorCode::document, "invalid image dimensions");
                }
            } else if (im.width || im.height) {
                throw Error(ErrorCode::document, "unexpected image");
            }
        } else if (im.width || im.height || !im.rgb.empty()) {
            throw Error(ErrorCode::document, "unexpected image");
        }
        total += b.text.size();
        if (b.level < 0 || b.level > 6 || b.text.empty() || total > limits::kTextBytes) {
            throw Error(ErrorCode::document, "invalid block or text limit exceeded");
        }
        validate_block_text(b, detached, coverage);
    }
    if (pending) {
        throw Error(ErrorCode::document, "incomplete panel group");
    }
    if (detached) {
        return;
    }
    // Resolve forward references only after collecting the complete anchor set.
    for (const auto& b : d.blocks) {
        for (const auto& link : b.links) {
            if (accepts_footnote_call(b)) {
                footnotes.erase(link.target);
            }
            if (!anchors.contains(link.target) && !reference_url(link.target)) {
                if (link.target.starts_with("bib:")) {
                    const auto& target = link.target;
                    const bool listed = std::ranges::any_of(d.blocks, [&](const Block& b) {
                        if (b.component.anchor == target) {
                            return true;
                        }
                        if (b.role != Role::reference) {
                            return false;
                        }
                        return std::ranges::any_of(
                            b.links, [&](const LinkSpan& item) { return item.target == target; });
                    });
                    if (listed) {
                        continue;
                    }
                }
                throw Error(ErrorCode::document, "missing link target: " + link.target);
            }
        }
    }
    if (!footnotes.empty()) {
        throw Error(ErrorCode::document, "missing footnote reference");
    }
}

static int drawing_backdrop_version(const Document& doc) {
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing && !block.image.rgb.empty()) {
            return 18;
        }
    }
    return 0;
}

void validate(const Document& d) {
    validate_impl(d, false);
}

// Choose the oldest wire format that can represent every feature.
// The decoder reads cumulative fields using the same version thresholds.
static int required_version(const Document& doc) {
    const int backdrop = drawing_backdrop_version(doc);
    const auto finish = [&](int version) {
        return std::max(version, backdrop);
    };
    if (std::ranges::any_of(doc.blocks, [](const Block& b) {
            return b.role == Role::figure &&
                   (b.image.pivot_x || b.image.pivot_y ||
                    (b.image.ref_width > 0 && b.image.ref_width != b.image.width) ||
                    (b.image.ref_height > 0 && b.image.ref_height != b.image.height));
        })) {
        return finish(17);
    }
    if (std::ranges::any_of(doc.profiles, [](const Profile& p) {
            return p.column_gap != 16 || p.separate_edges() || p.media.width || p.media.height;
        })) {
        return finish(14);
    }
    if (std::ranges::any_of(doc.blocks, [](const Block& b) {
            return std::ranges::any_of(b.appearance.spans, [](const Span& span) {
                return span.color >= 0 || span.decoration;
            });
        })) {
        return finish(16);
    }
    if (std::ranges::any_of(doc.blocks,
                            [](const Block& b) { return b.appearance.wire_rule_count() != 0; })) {
        return finish(14);
    }
    std::set<unsigned> regular;
    int version = doc.article ? 2 : 1;
    for (const auto& font : doc.fonts) {
        if (font.style) {
            version = 12;
            continue;
        }
        for (const auto& glyph : font.glyphs) {
            if (!regular.insert(glyph.codepoint).second) {
                return finish(13);
            }
        }
    }
    if (!doc.fonts.empty()) {
        return finish(std::max(version, 11));
    }
    if (std::ranges::any_of(doc.profiles,
                            [](const auto& profile) { return profile.gutter != 0; })) {
        return finish(11);
    }
    for (const auto& block : doc.blocks) {
        const auto& component = block.component;
        if (block.appearance.paragraph.first_indent || block.appearance.color != -1) {
            return finish(11);
        }
        if (component.style == NodeStyle::aligned) {
            version = std::max(version, 10);
        } else if (!component.grid.empty() ||
                   (!component.command.empty() &&
                    (block.role == Role::figure || (block.role == Role::table_row &&
                                                    block.text.find("|^|") != block.text.npos)))) {
            version = std::max(version, 9);
        } else if (features::needs_links(block)) {
            version = std::max(version, 8);
        } else if (component.style == NodeStyle::code) {
            version = std::max(version, 7);
        } else if (component.style == NodeStyle::drawing) {
            version = std::max(version, 6);
            if (!block.image.rgb.empty()) {
                version = std::max(version, 18);
            }
        } else if (!component.command.empty() && block.role != Role::normal) {
            version = std::max(version, 6);
        } else if (!component.command.empty() || block.appearance.active()) {
            version = std::max(version, 5);
        }
    }
    if (version >= 5) {
        return finish(version);
    }
    if (features::extended(doc)) {
        return finish(4);
    }
    return finish(features::has_math(doc) ? 3 : version);
}

static std::string
encode_fields(const Document& d, size_t limit, const objects::detail::Sink* sink) {
    using objects::detail::Part;
    validate(d);
    std::string out = "TYPS";
    auto put = [&](unsigned v) {
        for (int i = 0; i < 4; i++) {
            out.push_back(static_cast<char>(v & 255));
            v >>= 8;
        }
    };
    // A fixed field schema lets objects from unrelated documents share frames.
    auto emit = [&](Part part) {
        if (sink) {
            if (out.size() > limit) {
                throw Error(ErrorCode::document, "publication field budget exceeded");
            }
            limit -= out.size();
            (*sink)(part, out);
            out.clear();
        }
    };
    const int version = sink ? objects::detail::schema(d) : required_version(d);
    put(version);
    if (version >= 3) {
        put(d.article);
    }
    if (version >= 11) {
        put(unsigned(d.fonts.size()));
        if (sink) {
            out.clear();
        }
        for (auto& f : d.fonts) {
            if (version >= 12) {
                put(f.style);
            }
            put(unsigned(f.name.size()));
            out += f.name;
            put(unsigned(f.data.size()));
            out += f.data;
            put(unsigned(f.glyphs.size()));
            for (auto g : f.glyphs) {
                put(g.codepoint);
                put(g.gid);
                put(g.advance);
            }
            emit(Part::font);
        }
    }
    put(static_cast<unsigned>(d.profiles.size()));
    for (auto p : d.profiles) {
        put(page_units::encode(p.target.width, p.media.width));
        put(page_units::encode(p.target.height, p.media.height));
        put(p.margin);
        if (p.separate_edges()) {
            put(Profile::edge_marker);
            put(p.right_margin());
            put(p.bottom_margin());
            put(p.left_margin());
        }
        if (p.column_gap != 16) {
            put(Profile::gap_marker);
            put(p.column_gap);
        }
        put(p.columns);
        put(p.size);
        if (version >= 11) {
            put(p.gutter);
        }
    }
    emit(Part::profiles);
    if (!sink) {
        put(static_cast<unsigned>(d.blocks.size()));
    }
    for (auto& b : d.blocks) {
        put(b.level);
        if (d.article || version >= 4) {
            put(static_cast<unsigned>(b.role));
        }
        put(static_cast<unsigned>(b.text.size()));
        out += b.text;
        if (version >= 5) {
            auto& c = b.component;
            auto& a = b.appearance;
            put(unsigned(c.command.size()));
            out += c.command;
            put(unsigned(c.anchor.size()));
            out += c.anchor;
            put(unsigned(c.style));
            put(c.indent);
            put(a.size);
            put(a.face);
            put(a.inset);
            put(unsigned(a.spans.size()));
            for (auto span : a.spans) {
                put(span.start);
                put(span.end);
                put(span.face);
                if (version >= 16) {
                    const int rgba = span.color + 1;
                    put(rgba >> 16);
                    put(rgba & 65535);
                    put(span.decoration);
                }
            }
        }
        if (version >= 8) {
            put(unsigned(b.links.size()));
            for (const auto& link : b.links) {
                put(link.start);
                put(link.end);
                put(unsigned(link.target.size()));
                out += link.target;
            }
        }
        if (version >= 9) {
            auto& c = b.component;
            put(unsigned(c.grid.size()));
            out += c.grid;
            put(c.width_percent);
            put(c.caption_top);
            put(c.panel_index);
            put(c.panel_count);
            if (version >= 11) {
                int rgba = b.appearance.color + 1;
                put(rgba >> 16);
                put(rgba & 65535);
                put(b.appearance.paragraph.first_indent);
            }
        }
        if (version >= 14) {
            put(static_cast<unsigned>(b.appearance.wire_rule_count()));
            for (const auto& r : b.appearance.wire_rules()) {
                put(r.condition.min_width);
                put(r.condition.max_width);
                put(r.condition.min_height);
                put(r.condition.max_height);
                put(r.declaration.property);
                put(r.declaration.value >> 16);
                put(r.declaration.value & 65535);
            }
        }
        emit(Part::block);
        if (b.role == Role::figure) {
            put(b.image.width);
            put(b.image.height);
            out += b.image.rgb;
            if (version >= 17) {
                put(static_cast<unsigned>(static_cast<uint32_t>(b.image.pivot_x)));
                put(static_cast<unsigned>(static_cast<uint32_t>(b.image.pivot_y)));
                put(b.image.ref_width);
                put(b.image.ref_height);
            }
            emit(Part::attachment);
        } else if (version >= 18 && b.component.style == NodeStyle::drawing) {
            if (!b.image.rgb.empty()) {
                put(b.image.width);
                put(b.image.height);
                out += b.image.rgb;
            } else {
                put(0);
                put(0);
            }
            emit(Part::attachment);
        }
        for (auto& f : b.formulas) {
            put(f.display);
            put(f.number);
            put(f.width);
            put(f.ascent);
            put(f.descent);
            for (auto s : {&f.tex, &f.paths}) {
                put(static_cast<unsigned>(s->size()));
                out += *s;
            }
            if (version >= 4) {
                put(static_cast<unsigned>(f.breaks.size()));
                for (auto cut : f.breaks) {
                    put(cut.x);
                    put(cut.offset);
                    put(cut.penalty);
                }
            }
            emit(Part::attachment);
        }
        if (out.size() > limit) {
            throw Error(ErrorCode::document, "TYPS reflow data exceeds byte limit");
        }
    }
    return out;
}

std::string objects::encode_reflow(const Document& d, size_t limit) {
    return encode_fields(d, limit, nullptr);
}

int objects::detail::schema(const Document& doc) {
    return required_version(doc) > 16 ? 18 : 16;
}

void objects::detail::write_fields(const Document& doc, const objects::detail::Sink& sink) {
    encode_fields(doc, objects::kPayloadLimit - 20, &sink);
}

namespace {
class DocumentReader {
    const std::string& s_;
    size_t pos_ = 4;

    int get(unsigned limit = 8388608) {
        if (s_.size() - pos_ < 4) {
            throw Error(ErrorCode::document, "truncated TYPS");
        }
        unsigned v = 0;
        for (int i = 0; i < 4; i++) {
            v |= static_cast<unsigned>(static_cast<unsigned char>(s_[pos_++])) << (8 * i);
        }
        if (v > limit) {
            throw Error(ErrorCode::document, "oversized field");
        }
        return static_cast<int>(v);
    }

    std::string read_bytes(size_t length, const char* error) {
        if (length > s_.size() - pos_) {
            throw Error(ErrorCode::document, error);
        }
        auto value = s_.substr(pos_, length);
        pos_ += length;
        return value;
    }

    std::string field(size_t limit = 97, const char* error = "bad component string") {
        const size_t length = get();
        if (length > limit) {
            throw Error(ErrorCode::document, error);
        }
        return read_bytes(length, error);
    }

    void read_fonts(Document& d, int version) {
        int fonts = get();
        if (fonts > limits::kFonts) {
            throw Error(ErrorCode::document, "too many fonts");
        }
        while (fonts--) {
            FontResource f;
            if (version >= 12) {
                f.style = get();
            }
            f.name = field(128, "invalid font extent");
            f.data = field(8388608, "invalid font extent");
            int count = get();
            if (count > 65534) {
                throw Error(ErrorCode::document, "too many glyphs");
            }
            while (count-- > 0) {
                f.glyphs.push_back({unsigned(get()), unsigned(get()), get()});
            }
            d.fonts.push_back(std::move(f));
        }
    }

    void read_component(Block& b, int version) {
        auto& a = b.appearance;
        b.component = {field(), field(), static_cast<NodeStyle>(get()), get()};
        if (version < 10 && b.component.style == NodeStyle::aligned) {
            throw Error(ErrorCode::document, "unsupported aligned equation");
        }
        if (version < 8 && features::needs_links(b)) {
            throw Error(ErrorCode::document, "unsupported anchor");
        }
        if (version < 7 && b.component.style == NodeStyle::code) {
            throw Error(ErrorCode::document, "unsupported code node");
        }
        if (version < 6 && (b.component.style == NodeStyle::drawing ||
                            (!b.component.command.empty() && b.role != Role::normal))) {
            throw Error(ErrorCode::document, "unsupported v5 component");
        }
        a.size = get();
        a.face = get();
        a.inset = get();
        int n = get();
        if (n > 65536) {
            throw Error(ErrorCode::document, "too many inline styles");
        }
        while (n-- > 0) {
            Span span{get(), get(), get()};
            if (version >= 16) {
                const int hi = get();
                const int lo = get();
                if (hi > 256 || lo > 65535) {
                    throw Error(ErrorCode::document, "invalid text color");
                }
                span.color = hi * 65536 + lo - 1;
                span.decoration = get(1);
            }
            a.spans.push_back(span);
        }
        if (version >= 8) {
            int count = get();
            if (count > 65536) {
                throw Error(ErrorCode::document, "too many links");
            }
            while (count-- > 0) {
                b.links.push_back(
                    {get(), get(), field(kMaxReferenceUrlBytes, "invalid link length")});
            }
        }
        if (version >= 9) {
            auto& c = b.component;
            c.grid = field(97 + 1 + 256);
            c.width_percent = get();
            c.caption_top = get();
            c.panel_index = get();
            c.panel_count = get();
            if (version >= 11) {
                int hi = get();
                int lo = get();
                if (hi > 256 || lo > 65535) {
                    throw Error(ErrorCode::document, "invalid text color");
                }
                a.color = hi * 65536 + lo - 1;
                a.paragraph.first_indent = get();
            }
        } else if (b.role == Role::figure && !b.component.command.empty()) {
            throw Error(ErrorCode::document, "unsupported figure component");
        }
    }

    Formula read_formula(int version) {
        Formula f{get(), get(), get(), get(), get()};
        for (auto field : {&f.tex, &f.paths}) {
            *field = read_bytes(get(), "truncated formula");
        }
        if (version >= 4) {
            int cuts = get();
            if (cuts > 8192) {
                throw Error(ErrorCode::document, "excessive break count");
            }
            while (cuts--) {
                f.breaks.push_back({get(), get(), get()});
            }
        }
        return f;
    }

  public:
    explicit DocumentReader(const std::string& bytes) : s_(bytes) {}

    std::vector<FontResource> font_fields() {
        Document doc;
        read_fonts(doc, 16);
        if (pos_ != s_.size()) {
            throw Error(ErrorCode::document, "trailing font data");
        }
        doc.blocks.push_back({0, "."});
        validate(doc);
        return std::move(doc.fonts);
    }

    Document read(std::span<const size_t> ends = {}, bool detached = false) {
        int version = s_.starts_with("TYPS") ? get() : 0;
        if (version < 1 || version > 18 || version == 15) {
            throw Error(ErrorCode::document, "unsupported TYPS file");
        }
        Document d;
        d.article = version == 2;
        if (version >= 3) {
            int flag = get();
            if (flag > 1) {
                throw Error(ErrorCode::document, "invalid article flag");
            }
            d.article = flag != 0;
        }
        if (version >= 11) {
            read_fonts(d, version);
        }
        int n = get();
        if (n > limits::kProfiles) {
            throw Error(ErrorCode::document, "too many profiles");
        }
        while (n--) {
            const unsigned dimension_limit = version >= 14 ? page_units::kMarker + 20000000 : 20000;
            Profile p{{get(dimension_limit), get(dimension_limit)}, get(), get(), 0};
            if (version >= 14) {
                p.target.width = page_units::decode(p.target.width, p.media.width);
                p.target.height = page_units::decode(p.target.height, p.media.height);
            }
            if (version >= 14 && p.columns == Profile::edge_marker) {
                p.right = get();
                p.bottom = get();
                p.left = get();
                p.columns = get();
            }
            if (version >= 14 && p.columns == Profile::gap_marker) {
                p.column_gap = get(72);
                p.columns = get(4);
            }
            p.size = get();
            if (version >= 11) {
                p.gutter = get();
            }
            d.profiles.push_back(p);
        }
        n = get();
        if (n > limits::kBlocks) {
            throw Error(ErrorCode::document, "too many blocks");
        }
        if (!ends.empty() && ends.size() != static_cast<size_t>(n)) {
            throw Error(ErrorCode::document, "inconsistent object count");
        }
        int rule_budget = limits::kTotalRules;
        while (n--) {
            int level = get();
            auto role = (d.article || version >= 4) ? static_cast<Role>(get()) : Role::normal;
            d.blocks.push_back({level, read_bytes(get(), "truncated block"), role});
            auto& block = d.blocks.back();
            if (version >= 5) {
                read_component(block, version);
            }
            if (version >= 14) {
                int count = get();
                rule_budget -= count;
                if (count > 256 || rule_budget < 0) {
                    throw Error(ErrorCode::document, "too many style rules");
                }
                while (count-- > 0) {
                    StyleRule r{{get(), get(), get(), get()},
                                {static_cast<CssDeclaration::Property>(get()), 0}};
                    const int hi = get();
                    const int lo = get();
                    if (hi > 255 || lo > 65535) {
                        throw Error(ErrorCode::document, "invalid style value");
                    }
                    r.declaration.value = hi * 65536 + lo;
                    block.appearance.append_rule(r);
                }
            }
            if (role >= Role::table_head && version < 4) {
                throw Error(ErrorCode::document, "unsupported role");
            }
            if (role == Role::figure) {
                int w = get();
                int h = get();
                auto count = 3ULL * w * h;
                if (count > 8388608) {
                    throw Error(ErrorCode::document, "truncated raster");
                }
                block.image = {w, h, read_bytes(count, "truncated raster")};
                if (version >= 17) {
                    block.image.pivot_x = get(0xffffffffu);
                    block.image.pivot_y = get(0xffffffffu);
                    block.image.ref_width = get();
                    block.image.ref_height = get();
                }
            } else if (version >= 18 && block.component.style == NodeStyle::drawing) {
                int w = get();
                int h = get();
                if (w > 0 || h > 0) {
                    if (w < 1 || h < 1) {
                        throw Error(ErrorCode::document, "invalid drawing raster");
                    }
                    auto count = 3ULL * w * h;
                    if (count > 8388608) {
                        throw Error(ErrorCode::document, "truncated raster");
                    }
                    block.image = {w, h, read_bytes(count, "truncated raster")};
                }
            }
            if (version >= 3) {
                for (char c : block.text) {
                    if (c == 1) {
                        block.formulas.push_back(read_formula(version));
                    }
                }
            }
            if (!ends.empty() && pos_ != ends[d.blocks.size() - 1]) {
                throw Error(ErrorCode::document, "inconsistent block extent");
            }
        }
        if (pos_ != s_.size()) {
            throw Error(ErrorCode::document, "trailing data");
        }
        validate_impl(d, detached);
        return d;
    }
};
} // namespace

std::vector<FontResource> objects::detail::read_font_fields(const std::string& data) {
    return DocumentReader(data).font_fields();
}

Document
objects::detail::read_fields(const std::string& data, std::span<const size_t> ends, bool detached) {
    return DocumentReader(data).read(ends, detached);
}

std::string encode(const Document& d) {
    return objects::encode_reflow(d, 16 * 1024 * 1024);
}

Document objects::decode_reflow(const std::string& bytes) {
    return DocumentReader(bytes).read();
}
} // namespace typiset
