#pragma once
#include <algorithm>
#include <functional>
#include <cstdint>
#include <string_view>
#include <vector>

namespace typiset::flow {
// Keep the separator on the preceding line. Never synthesize punctuation in
// identifiers, compound terms or link labels, or split the slashes in ://.
inline bool separator_break(unsigned left, unsigned right) {
    return (left == '-' || left == '/' || left == '_' || left == '.' || left == '?' ||
            left == '&' || left == '=') &&
           ((right >= 'a' && right <= 'z') || (right >= 'A' && right <= 'Z') ||
            (right >= '0' && right <= '9'));
}

// Keep the DOI label with the identifier when a preceding break is available.
inline bool doi_boundary(std::string_view text, size_t pos) {
    if (pos < 4 || !text.substr(pos).starts_with("10."))
        return false;
    const auto label = text.substr(pos - 4, 4);
    return (label == "DOI " || label == "doi ") && (pos == 4 || text[pos - 5] == ' ');
}

// Prefer the preceding path separator over detaching a short file extension.
inline bool file_extension(std::string_view text, size_t pos, size_t previous) {
    if (previous < 2 || previous >= pos || text[previous - 1] != '/' ||
        text[previous - 2] == '/' || text[pos - 1] != '.' || pos - previous > 32)
        return false;
    size_t i = pos;
    while (i < text.size() && i - pos < 6 &&
           ((text[i] >= 'a' && text[i] <= 'z') || (text[i] >= 'A' && text[i] <= 'Z')))
        ++i;
    return i > pos && i - pos <= 5 &&
           (i == text.size() || text[i] == ' ' || text[i] == ')');
}

// Find the fewest lines first. Balance minimizes squared slack on all lines;
// pretty scores word spacing and short tails. Units are thousandths of a point, as in HBox.
// An empty result requests the normal streaming breaker: no partial plan
// survives an oversized word or an exhausted paragraph budget.
template <class Measure>
std::vector<size_t> balanced_breaks(std::string_view text,
                                    int first,
                                    int rest,
                                    int space,
                                    Measure measure,
                                    bool pretty = false,
                                    bool hyphenate = false,
                                    const std::function<bool(size_t, int)>& short_tail = {},
                                    const std::vector<bool>& boundaries = {}) {
    constexpr size_t word_limit = 2048;
    constexpr size_t probe_limit = 200000;
    if (text.empty() || text.size() > 65536 || text.front() == ' ' || first <= 0 || rest <= 0) {
        return {};
    }

    struct Word {
        size_t begin, end;
        int width;
        int following;
    };

    std::vector<Word> words;
    const int widest = std::max(first, rest);
    for (size_t i = 0; i < text.size();) {
        if (words.size() == word_limit) {
            return {};
        }
        const auto begin = i;
        int width = 0;
        while (i < text.size() && text[i] != ' ') {
            const int glyph = measure(i++);
            if (glyph > widest - width) {
                return {};
            }
            width += glyph;
            if (!boundaries.empty() && boundaries[i]) {
                break;
            }
        }
        const auto end = i;
        while (i < text.size() && text[i] == ' ') {
            ++i;
        }
        const auto gap = std::min<std::int64_t>(widest + 1, std::int64_t(i - end) * space);
        words.push_back({begin, end, width, static_cast<int>(gap)});
    }

    struct Best {
        size_t lines;
        std::int64_t cost;
        size_t next;
        bool violation = false;
    };

    const auto n = words.size();
    std::vector<Best> plan(n + 1, Best{n + 1, 0, n});
    plan[n] = {0, 0, n};
    size_t probes = 0;
    for (size_t i = n; i-- > 0;) {
        int slack = i == 0 ? first : rest;
        auto& best = plan[i];
        for (size_t j = i; j < n; ++j) {
            if (++probes > probe_limit) {
                return {};
            }
            slack -= words[j].width;
            if (slack < 0) {
                break;
            }
            const auto& tail = plan[j + 1];
            std::int64_t penalty = std::int64_t(slack) * slack;
            if (pretty) {
                // Body copy has a ragged final line. Discourage very short
                // tails and concentrate less stretch in sparsely spaced lines.
                const auto measure_width = i == 0 ? first : rest;
                const auto ratio = std::int64_t(slack) * 1000 / measure_width;
                if (j + 1 == n) {
                    penalty = i && i == j && ratio > 666 ? 250000 : 0;
                } else {
                    penalty = ratio * ratio / static_cast<std::int64_t>(std::max<size_t>(1, j - i));
                }
            }
            const auto cost = tail.cost + penalty;
            // Prefer a feasible tail, retaining the normal plan if none fits.
            const bool violation = tail.violation || (i && j + 1 == n && short_tail &&
                                                      short_tail(words[i].begin, rest - slack));
            if (tail.lines < n && (best.lines > n || (violation != best.violation
                                                          ? !violation
                                                          : tail.lines + 1 < best.lines ||
                                                                (tail.lines + 1 == best.lines &&
                                                                 cost <= best.cost)))) {
                best = {tail.lines + 1, cost, j + 1, violation};
            }
            slack -= words[j].following;
            if (slack < 0) {
                break;
            }
        }
    }
    if (plan.front().lines > n) {
        return {};
    }
    std::vector<size_t> ends;
    for (size_t i = 0; i < n; i = plan[i].next) {
        const auto next = plan[i].next;
        if (pretty && hyphenate && next < n && (!short_tail || plan.front().violation)) {
            int slack = i == 0 ? first : rest;
            for (size_t j = i; j < next; ++j) {
                slack -= words[j].width + (j + 1 < next ? words[j].following : 0);
            }
            if (slack > space * static_cast<std::int64_t>(next - i - 1)) {
                return {};
            }
        }
        ends.push_back(words[next - 1].end);
    }
    return ends;
}
} // namespace typiset::flow
