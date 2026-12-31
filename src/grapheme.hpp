#pragma once
#include "utf8.hpp"
#include <cstddef>
#include <hb.h>
#include <utility>
#include <vector>

namespace typiset {
namespace grapheme_detail {
enum class H { other, l, v, t, lv, lvt };

inline H hangul(unsigned c) {
    if ((c >= 0x1100 && c <= 0x115f) || (c >= 0xa960 && c <= 0xa97c)) {
        return H::l;
    }
    if ((c >= 0x1160 && c <= 0x11a7) || (c >= 0xd7b0 && c <= 0xd7c6)) {
        return H::v;
    }
    if ((c >= 0x11a8 && c <= 0x11ff) || (c >= 0xd7cb && c <= 0xd7fb)) {
        return H::t;
    }
    if (c >= 0xac00 && c <= 0xd7a3) {
        return (c - 0xac00) % 28 ? H::lvt : H::lv;
    }
    return H::other;
}

inline bool joins(H a, H b) {
    return (a == H::l && (b == H::l || b == H::v || b == H::lv || b == H::lvt)) ||
           ((a == H::lv || a == H::v) && (b == H::v || b == H::t)) ||
           ((a == H::lvt || a == H::t) && b == H::t);
}

inline bool regional(unsigned c) {
    return c >= 0x1f1e6 && c <= 0x1f1ff;
}

inline bool pictograph(unsigned c) {
    return (c >= 0x1f000 && c <= 0x1faff && !regional(c)) || (c >= 0x2300 && c <= 0x27ff) ||
           (c >= 0x2b00 && c <= 0x2bff) || c == 0xa9 || c == 0xae || c == 0x2122 || c == 0x3030 ||
           c == 0x3299;
}
} // namespace grapheme_detail

// Shared fallback boundaries for common extended graphemes. Keep byte
// offsets in the original source for both subsetting and text layout.
inline std::vector<std::pair<size_t, size_t>> grapheme_ranges(std::string_view text) {
    using namespace grapheme_detail;
    auto* unicode = hb_unicode_funcs_get_default();
    std::vector<std::pair<size_t, size_t>> ranges;
    unsigned prev = 0;
    bool prev_control = false;
    bool odd_ri = false;
    bool pict = false;
    bool virama = false;
    hb_script_t script = HB_SCRIPT_INVALID;
    H last = H::other;
    for (size_t pos = 0; pos < text.size();) {
        const size_t byte = pos;
        const auto cp = next_utf8(text, pos);
        const auto cat = hb_unicode_general_category(unicode, cp);
        const bool mark = cat == HB_UNICODE_GENERAL_CATEGORY_NON_SPACING_MARK ||
                          cat == HB_UNICODE_GENERAL_CATEGORY_SPACING_MARK ||
                          cat == HB_UNICODE_GENERAL_CATEGORY_ENCLOSING_MARK;
        const bool extend = mark || cp == 0x200c || cp == 0x200d ||
                            (cp >= 0x1f3fb && cp <= 0x1f3ff) || (cp >= 0xe0020 && cp <= 0xe007f);
        const bool control = !extend && (cat == HB_UNICODE_GENERAL_CATEGORY_CONTROL ||
                                         cat == HB_UNICODE_GENERAL_CATEGORY_FORMAT ||
                                         cat == HB_UNICODE_GENERAL_CATEGORY_LINE_SEPARATOR ||
                                         cat == HB_UNICODE_GENERAL_CATEGORY_PARAGRAPH_SEPARATOR);
        const H syllable = hangul(cp);
        const bool join = extend || joins(last, syllable) || (odd_ri && regional(cp)) ||
                          (prev == 0x200d && pict && pictograph(cp)) ||
                          (virama && cat == HB_UNICODE_GENERAL_CATEGORY_OTHER_LETTER &&
                           hb_unicode_script(unicode, cp) == script);
        if (byte && ((prev == 13 && cp == 10) || (!prev_control && !control && join))) {
            ranges.back().second = pos;
        } else {
            ranges.emplace_back(byte, pos);
        }
        if (!extend) {
            script = hb_unicode_script(unicode, cp);
            pict = pictograph(cp);
            virama = false;
        }
        if (mark && hb_unicode_combining_class(unicode, cp) == HB_UNICODE_COMBINING_CLASS_VIRAMA) {
            virama = true;
        }
        if (cp == 0x200c) {
            virama = false;
        }
        odd_ri = regional(cp) && !odd_ri;
        prev_control = control;
        last = syllable;
        prev = cp;
    }
    return ranges;
}
} // namespace typiset
