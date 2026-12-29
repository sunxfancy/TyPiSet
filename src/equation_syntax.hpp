#pragma once
#include <string_view>

namespace typiset {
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
} // namespace typiset
