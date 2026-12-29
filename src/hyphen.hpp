#pragma once
#include "../third_party/hyphen/en_us.hpp"
#include <typiset/typiset.hpp>
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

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
    size_t link = 0;
    std::string_view text = b.text;
    for (size_t i = 0; i < text.size();) {
        if (!letter(text[i])) {
            ++i;
            continue;
        }
        size_t begin = i++;
        bool plain = true;
        while (i < text.size() && letter(text[i])) {
            if (text[i] < 'a') {
                plain = false;
            }
            ++i;
        }
        if (!plain || i - begin < 5 || i - begin > 64) {
            continue;
        }
        if (begin && std::string_view(" ([{\"'").find(text[begin - 1]) == text.npos) {
            continue;
        }
        if (i < text.size() && std::string_view(" )]}\"'.,:;!?").find(text[i]) == text.npos) {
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
        static const Dictionary dict;
        dict.mark(text.substr(begin, i - begin), marks.data() + begin);
    }
    return marks;
}
} // namespace typiset::english
