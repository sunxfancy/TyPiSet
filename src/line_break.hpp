#pragma once
#include <algorithm>
#include <cstdint>
#include <string_view>
#include <vector>

namespace typiset::flow {
// Find the fewest lines first, then minimize squared slack across all lines,
// including the last. Units are thousandths of a point, as in HBox.
// An empty result requests the normal streaming breaker: no partial plan
// survives an oversized word or an exhausted paragraph budget.
template <class Measure>
std::vector<size_t>
balanced_breaks(std::string_view text, int first, int rest, int space, Measure measure) {
    constexpr size_t word_limit = 2048;
    constexpr size_t probe_limit = 200000;
    if (text.empty() || text.size() > 65536 || text.front() == ' ' || first <= 0 || rest <= 0) {
        return {};
    }

    struct Word {
        size_t end;
        int width;
        int following;
    };

    std::vector<Word> words;
    const int widest = std::max(first, rest);
    for (size_t i = 0; i < text.size();) {
        if (words.size() == word_limit) {
            return {};
        }
        int width = 0;
        while (i < text.size() && text[i] != ' ') {
            const int glyph = measure(i++);
            if (glyph > widest - width) {
                return {};
            }
            width += glyph;
        }
        const auto end = i;
        while (i < text.size() && text[i] == ' ') {
            ++i;
        }
        const auto gap = std::min<std::int64_t>(widest + 1, std::int64_t(i - end) * space);
        words.push_back({end, width, static_cast<int>(gap)});
    }

    struct Best {
        size_t lines;
        std::int64_t cost;
        size_t next;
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
            const auto cost = tail.cost + std::int64_t(slack) * slack;
            if (tail.lines + 1 < best.lines ||
                (tail.lines + 1 == best.lines && cost <= best.cost)) {
                best = {tail.lines + 1, cost, j + 1};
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
        ends.push_back(words[plan[i].next - 1].end);
    }
    return ends;
}
} // namespace typiset::flow
