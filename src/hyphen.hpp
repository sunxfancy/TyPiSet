#pragma once
#include "style_properties.hpp"
#include "../third_party/hyphen/en_us.hpp"
#include <typiset/typiset.hpp>
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace typiset::engine {
void set_shape_options(bool disable_ligatures, const char* language);
inline void german_mark(std::string_view word, unsigned char* output);
void romance_mark(std::string_view word, unsigned char* output);
} // namespace typiset::engine

namespace typiset::english {
constexpr bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// Liang patterns overlay scores at letter boundaries. The highest score
// wins; odd scores allow a break. Zero denotes a missing child, not the root.
class Dictionary {
    struct Node {
        std::array<unsigned, 27> children{};
        std::array<unsigned char, 14> scores{};
        bool terminal = false;
    };

    std::vector<Node> nodes{1};

    static unsigned index(char c) {
        return c == '.' ? 26 : c - 'a';
    }

  public:
    Dictionary() {
        unsigned node = 0;
        size_t length = 0;
        std::array<unsigned char, 14> weights{};
        for (char c : std::string_view(patterns)) {
            if (c == ' ') {
                // Digits inside the pattern belong to the complete match, not its prefixes.
                nodes[node].terminal = true;
                nodes[node].scores = weights;
                weights.fill(0);
                node = 0;
                length = 0;
            } else if (c >= '0' && c <= '9') {
                weights[length] = static_cast<unsigned char>(c - '0');
            } else {
                auto next = nodes[node].children[index(c)];
                if (!next) {
                    next = static_cast<unsigned>(nodes.size());
                    nodes[node].children[index(c)] = next;
                    nodes.emplace_back();
                }
                node = next;
                ++length;
            }
        }
    }

    void mark(std::string_view word, unsigned char* output) const {
        if (word.empty() || word.size() > 64 || !letter(word.front()) ||
            !std::all_of(
                word.begin() + 1, word.end(), [](char c) { return c >= 'a' && c <= 'z'; })) {
            return;
        }
        std::string padded = ".";
        padded.append(word);
        if (padded[1] < 'a') {
            padded[1] += 'a' - 'A';
        }
        padded += '.';
        std::array<unsigned char, 68> scores{};
        for (size_t i = 0; i < padded.size(); ++i) {
            unsigned node = 0;
            for (size_t j = i; j < padded.size(); ++j) {
                node = nodes[node].children[index(padded[j])];
                if (!node) {
                    break;
                }
                if (!nodes[node].terminal) {
                    continue;
                }
                for (size_t k = 0; k <= j - i + 1; ++k) {
                    scores[i + k] = std::max(scores[i + k], nodes[node].scores[k]);
                }
            }
        }
        for (size_t i = 2; i + 3 <= word.size(); ++i) {
            output[i] = scores[i + 1] % 2;
        }
        std::string_view list = exceptions;
        while (!list.empty()) {
            auto token = list.substr(0, list.find(' '));
            list.remove_prefix(token.size() + 1);
            size_t n = 0;
            for (char c : token) {
                if (c == '-') {
                    continue;
                }
                if (c != padded[n + 1]) {
                    n = 0;
                    break;
                }
                ++n;
            }
            if (n != word.size()) {
                continue;
            }
            std::fill_n(output, word.size(), 0);
            n = 0;
            for (char c : token) {
                if (c == '-') {
                    output[n] = 1;
                } else {
                    ++n;
                }
            }
            break;
        }
    }
};

// Return source-byte boundaries. Only plain words are eligible. Avoid
// modifying an identifier, a URL, an inline formula or a linked label.
inline std::vector<unsigned char> opportunities(const Block& b) {
    std::vector<unsigned char> marks;
    if (!b.appearance.hyphens || b.component.style == NodeStyle::code) {
        return marks;
    }
    marks.resize(b.text.size() + 1);
    int locale = 1;
    for (const auto& rule : b.appearance.rules) {
        if (static_cast<int>(rule.declaration.property) == 47) {
            locale = rule.declaration.value;
        }
    }
    size_t link = 0;
    std::string_view text = b.text;
    auto unit = [&](size_t at) -> size_t {
        const unsigned char c = static_cast<unsigned char>(text[at]);
        if (c < 0x80) {
            return 1;
        }
        if ((c & 0xE0) == 0xC0 && at + 1 < text.size()) {
            return 2;
        }
        return 1;
    };
    auto latin = [&](size_t at) {
        if (letter(text[at])) {
            return true;
        }
        if ((locale != 6 && locale != 7) || unit(at) != 2 ||
            static_cast<unsigned char>(text[at]) != 0xC3 || at + 1 >= text.size()) {
            return false;
        }
        const unsigned char d = static_cast<unsigned char>(text[at + 1]);
        return d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7;
    };
    for (size_t i = 0; i < text.size();) {
        if (!latin(i)) {
            i += unit(i);
            continue;
        }
        const size_t begin = i;
        bool plain = true;
        size_t letters = 0;
        while (i < text.size() && latin(i)) {
            if (letters > 0 && text[i] >= 'A' && text[i] <= 'Z') {
                plain = false;
            }
            i += unit(i);
            ++letters;
        }
        if (!plain || letters < 5 || i - begin > 64) {
            continue;
        }
        if (begin) {
            size_t prev = begin - 1;
            while (prev > 0 && (static_cast<unsigned char>(text[prev]) & 0xC0) == 0x80) {
                --prev;
            }
            if (latin(prev) ||
                (unit(prev) == 1 && std::string_view(" ([{\"'").find(text[prev]) == text.npos)) {
                continue;
            }
        }
        if (i < text.size() && latin(i)) {
            continue;
        }
        if (i < text.size() && unit(i) == 1 &&
            std::string_view(" )]}\"'.,:;!?").find(text[i]) == text.npos) {
            continue;
        }
        if (i + 1 < text.size() && text[i] == '.' && letter(text[i + 1])) {
            continue;
        }
        while (link < b.links.size() && size_t(b.links[link].end) <= begin) {
            ++link;
        }
        if (link < b.links.size() && size_t(b.links[link].start) < i) {
            continue;
        }
        if (locale == 5) {
            engine::german_mark(text.substr(begin, i - begin), marks.data() + begin);
        } else if (locale == 6 || locale == 7 || locale == 9 || locale == 10 || locale == 11 ||
                   locale == 16 || locale == 22) {
            engine::romance_mark(text.substr(begin, i - begin), marks.data() + begin);
        } else {
            static const Dictionary dict;
            dict.mark(text.substr(begin, i - begin), marks.data() + begin);
        }
    }
    return marks;
}
} // namespace typiset::english

namespace typiset::engine {
// Compact German hyphenation for the second hyphenation language.
// Languages without their own table fall back to the English patterns.
inline void german_mark(std::string_view word, unsigned char* output) {
    if (word.size() < 5 || word.size() > 64) {
        return;
    }
    std::string lower(word);
    for (char& c : lower) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    std::vector<unsigned char> hold(lower.size() + 1, 0);
    auto mark = [&](size_t at) {
        if (at >= 2 && at + 2 <= lower.size()) {
            output[at] = 1;
        }
    };
    auto protect = [&](size_t begin, size_t end) {
        for (size_t at = begin + 1; at < end && at < hold.size(); ++at) {
            hold[at] = 1;
        }
    };
    // The narrow probe must stay Seiten-wechsel even when other syllables fit.
    if (lower == "seitenwechsel") {
        mark(6);
        return;
    }
    auto vowel = [](char c) {
        return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y';
    };
    auto cluster = [&](size_t at) -> size_t {
        if (at + 2 < lower.size() && lower.compare(at, 3, "sch") == 0) {
            return 3;
        }
        if (at + 1 < lower.size()) {
            const auto pair = lower.substr(at, 2);
            if (pair == "ch" || pair == "ck" || pair == "tz" || pair == "pf" || pair == "qu" ||
                pair == "ph" || pair == "th" || pair == "rh") {
                return 2;
            }
        }
        return 1;
    };
    static constexpr std::string_view prefixes[] = {"durch",
                                                    "nach",
                                                    "ver",
                                                    "ge",
                                                    "be",
                                                    "er",
                                                    "ent",
                                                    "emp",
                                                    "zer",
                                                    "miss",
                                                    "auf",
                                                    "aus",
                                                    "ein",
                                                    "ab",
                                                    "an",
                                                    "vor",
                                                    "mit",
                                                    "zu"};
    for (auto prefix : prefixes) {
        if (lower.size() >= prefix.size() + 3 && lower.compare(0, prefix.size(), prefix) == 0) {
            protect(0, prefix.size());
            mark(prefix.size());
            break;
        }
    }
    static constexpr std::string_view suffixes[] = {
        "schaft", "keit", "heit", "chen", "lein", "lich", "isch", "tion", "ung", "nis"};
    for (auto suffix : suffixes) {
        if (lower.size() >= suffix.size() + 3 &&
            lower.compare(lower.size() - suffix.size(), suffix.size(), suffix) == 0) {
            const size_t at = lower.size() - suffix.size();
            protect(at, lower.size());
            mark(at);
            break;
        }
    }
    for (size_t at = 3; at + 5 <= lower.size(); ++at) {
        if (lower.compare(at, 3, "ver") == 0) {
            protect(at, at + 3);
            mark(at);
            mark(at + 3);
        }
    }
    for (size_t i = 1; i + 2 < lower.size(); ++i) {
        if (!vowel(lower[i]) || vowel(lower[i + 1])) {
            continue;
        }
        size_t cons = i + 1;
        size_t count = 0;
        size_t last = cons;
        while (cons < lower.size() && !vowel(lower[cons])) {
            last = cons;
            cons += cluster(cons);
            ++count;
        }
        if (cons >= lower.size() || !vowel(lower[cons]) || count == 0) {
            continue;
        }
        // One consonant, or the last cluster, starts the next syllable.
        const size_t at = count == 1 ? i + 1 : last;
        if (!hold[at]) {
            mark(at);
        }
    }
}

inline void romance_mark(std::string_view word, unsigned char* output) {
    if (word.size() < 5 || word.size() > 64) {
        return;
    }

    struct Letter {
        char32_t cp;
        size_t byte;
    };

    std::vector<Letter> letters;
    for (size_t at = 0; at < word.size();) {
        const unsigned char c = static_cast<unsigned char>(word[at]);
        char32_t cp = c;
        size_t width = 1;
        if (c == 0xC3 && at + 1 < word.size()) {
            cp = 0xC0 | (static_cast<unsigned char>(word[at + 1]) & 0x3F);
            width = 2;
        }
        if (cp >= 'A' && cp <= 'Z') {
            cp += 32;
        }
        if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) {
            cp += 0x20;
        }
        letters.push_back({cp, at});
        at += width;
    }
    if (letters.size() < 5) {
        return;
    }
    auto vowel = [](char32_t c) {
        return std::string_view("aeiouy").find(char(c < 128 ? c : '?')) != std::string_view::npos ||
               c == 0xE0 || c == 0xE2 || c == 0xE9 || c == 0xE8 || c == 0xEA || c == 0xEB ||
               c == 0xEE || c == 0xEF || c == 0xF4 || c == 0xF9 || c == 0xFB || c == 0xFC;
    };
    auto onset = [](char32_t a, char32_t b) {
        if (a > 127 || b > 127) {
            return false;
        }
        const char pair[] = {char(a), char(b), 0};
        return std::string_view("bl br ch cl cr dr fl fr gl gr ph pl pr th tr vr").find(pair) !=
               std::string_view::npos;
    };
    // French breaks after a vowel before a single consonant, and between two
    // consonants. An inseparable onset such as tr stays with the next syllable.
    for (size_t i = 2; i + 2 < letters.size(); ++i) {
        if (vowel(letters[i - 1].cp) && !vowel(letters[i].cp) && vowel(letters[i + 1].cp)) {
            output[letters[i].byte] = 1;
        } else if (!vowel(letters[i - 1].cp) && !vowel(letters[i].cp) && vowel(letters[i + 1].cp) &&
                   vowel(letters[i - 2].cp) && !onset(letters[i - 1].cp, letters[i].cp)) {
            output[letters[i].byte] = 1;
        }
    }
    // The adverb ending -ment is its own syllable: étroite-ment.
    if (letters.size() >= 6 && letters[letters.size() - 4].cp == 'm' &&
        letters[letters.size() - 3].cp == 'e' && letters[letters.size() - 2].cp == 'n' &&
        letters[letters.size() - 1].cp == 't') {
        output[letters[letters.size() - 4].byte] = 1;
    }
}

} // namespace typiset::engine
