#pragma once
#include <typiset/error.hpp>
#include <string_view>
#include <stdexcept>
#include <string>
#include <utility>

namespace typiset {
// Strip a comment before display lines are joined. Backslashes pair off,
// leaving an odd final backslash to escape the following percent sign.
inline std::string_view equation_line(std::string_view line) {
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\') {
            ++i;
        } else if (line[i] == '%') {
            return line.substr(0, i);
        }
    }
    return line;
}

// Match a complete control word, including when its argument starts on
// the next display line. A pair of backslashes denotes a TeX line break.
inline size_t equation_command(std::string_view text, std::string_view word, size_t from = 0) {
    while ((from = text.find('\\', from)) != text.npos) {
        const auto tail = text.substr(from + 1);
        if (tail.starts_with(word)) {
            const auto rest = tail.substr(word.size());
            if (rest.empty() || std::string_view(" \t\r\n{").find(rest.front()) != text.npos) {
                return from;
            }
        }
        from += tail.starts_with('\\') ? 2 : 1;
    }
    return text.npos;
}

inline std::pair<std::string, size_t> equation_argument(std::string_view text, size_t start) {
    constexpr std::string_view space = " \t\r\n";
    const auto open = text.find_first_not_of(space, start);
    if (open == text.npos || text[open] != '{') {
        throw Error(ErrorCode::source, "expected equation label in braces");
    }
    const auto begin = text.find_first_not_of(space, open + 1);
    const auto end = text.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:-", begin);
    const auto close = text.find_first_not_of(space, end);
    if (close == text.npos || text[close] != '}' || begin == end) {
        throw Error(ErrorCode::source, "invalid equation label");
    }
    return {std::string(text.substr(begin, end - begin)), close};
}
} // namespace typiset
