#pragma once
#include <typiset/typiset.hpp>

// Extra CSS properties travel in v14 style-rule records. IDs 53–104 have no
// Appearance slot, so old manuscripts keep the same wire bytes.
namespace typiset::engine {
enum class Extra : int {
    legacy_paper = 53,
    protrusion = 54,
    expansion = 55,
    tracking = 56,
    extra_kern = 57,
    ligatures = 58,
    locale = 59,
    page_color = 60,
    show_frame = 61,
    include_head = 62,
    include_foot = 63,
    margin_par = 64,
    opacity = 65,
    twoside = 66,
    series_step = 67,
    figure_height = 68,
    figure_total_height = 69,
    figure_scale = 70,
    caption_margin = 71,
    caption_align = 72,
    fontset = 73,
    blend = 74,
    mask = 75,
    reverse_notes = 76,
    show_crop = 77,
    no_margin_par = 78,
    microtype = 79,
    figure_width = 80,
    figure_height_percent = 81,
    caption_style = 82,
    figure_origin_align = 83,
    caption_font = 84,
    author_columns,
    author_min_width,
    rule_above,
    rule_below,
    rule_above_gap,
    rule_below_gap,
    small_caps,
    run_in,
    number_period,
    affiliation_notes,
    appendix_after_references,
    top_float_limit,
    justify_columns,
    sequential_columns,
    compact_math,
    min_last_line,
    min_margin_top,
    max_margin_top,
    min_margin_bottom,
    max_margin_bottom
};

inline int extra(const Appearance& style, Extra property, int fallback = 0) {
    for (auto rule = style.rules.rbegin(); rule != style.rules.rend(); ++rule) {
        if (static_cast<int>(rule->declaration.property) == static_cast<int>(property)) {
            return rule->declaration.value;
        }
    }
    return fallback;
}

inline void set_extra(Appearance& style, Extra property, int value) {
    for (auto& rule : style.rules) {
        if (static_cast<int>(rule.declaration.property) == static_cast<int>(property)) {
            rule.declaration.value = value;
            return;
        }
    }
    StyleRule rule{};
    rule.declaration.property = static_cast<CssDeclaration::Property>(property);
    rule.declaration.value = value;
    style.rules.push_back(rule);
}

struct TextSpacing {
    int tracking;
    int protrusion;
    int expansion;
    int kerning;
    int word_spacing;
};

inline TextSpacing text_spacing(const Appearance& style) {
    const bool micro = extra(style, Extra::microtype) != 0;
    return {style.font.letter_spacing ? style.font.letter_spacing / 100
                                      : extra(style, Extra::tracking),
            extra(style, Extra::protrusion, micro ? 350 : 0),
            extra(style, Extra::expansion, micro ? 20 : 0),
            extra(style, Extra::extra_kern, micro ? 1 : 0),
            style.font.word_spacing ? style.font.word_spacing / 100 : (micro ? 40 : 0)};
}
} // namespace typiset::engine
