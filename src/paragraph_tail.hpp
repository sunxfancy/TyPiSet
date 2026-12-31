#pragma once
#include "utf8.hpp"

namespace typiset {
inline bool short_tail(std::string_view text) {
    int words = 0;
    int characters = 0;
    bool in_word = false;
    for (size_t pos = 0; pos < text.size();) {
        if (characters > 3 || words > 2) {
            return false;
        }
        const auto c = typiset::next_utf8(text, pos);
        if (typiset::format_control(c)) {
            continue;
        }
        if (c <= 32 || c == 0xa0 || c == 0x3000 || (c >= 0x2000 && c <= 0x200a)) {
            in_word = false;
        } else if ((c >= 0x3040 && c <= 0x30ff) || (c >= 0x3400 && c <= 0x9fff) ||
                   (c >= 0xac00 && c <= 0xd7af) || (c >= 0x20000 && c <= 0x323af)) {
            ++characters;
            in_word = false;
        } else if (!in_word && std::u32string_view(U".,!?;:，。！？、；：“”‘’（）")
                                   .find(c) == std::u32string_view::npos) {
            ++words;
            in_word = true;
        }
    }
    return characters ? characters + 2 * words <= 3 : words > 0 && words <= 2;
}

// Percentages are stored in hundredths of a percent. A negative minimum
// retains the default diagnostic for documents without a width constraint.
struct ParagraphTail {
    int minimum;
    bool pretty;

    bool too_short(std::string_view text, double used, double available) const {
        return used * 10000 + 1e-6 < available * minimum ||
               ((pretty || minimum < 0) && short_tail(text));
    }
};
} // namespace typiset
