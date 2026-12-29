#pragma once
#include "inline_math.hpp"

namespace typiset {
// Called both before inline expansion and after citation markers are inserted.
// TeX can have unmatched square brackets, e.g. a half-open interval.
inline size_t image_separator(std::string_view line) {
    if (!line.starts_with("![") || !line.ends_with(')')) {
        return line.npos;
    }
    size_t depth = 1;
    for (size_t i = 2; i < line.size();) {
        if (line.substr(i).starts_with("\\$")) {
            i += 2;
            continue;
        }
        if (line[i] == '$' || line[i] == '\\') {
            const auto math = inline_math_at(line, i);
            if (math.delimiter) {
                i = math.end + math.delimiter;
                continue;
            }
        }
        if (line[i] == '[') {
            ++depth;
        }
        if (line[i] == ']' && --depth == 0) {
            return line.substr(i).starts_with("](") && line.size() - i > 3 ? i : line.npos;
        }
        ++i;
    }
    return line.npos;
}
} // namespace typiset
