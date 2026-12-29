#pragma once
#include "inline_math.hpp"
#include <string>

namespace typiset {
// Source rows can contain TeX. Archived rows already use formula placeholders.
// A backslash escapes a pipe only after an even number of other backslashes.
inline size_t next_pipe(std::string_view row, size_t i, bool source = false) {
    bool escaped = false;
    while (i < row.size()) {
        if (row[i] == '|' && !escaped) {
            return i;
        }
        if (source && (row[i] == '$' || row[i] == '\\')) {
            if (row.substr(i).starts_with("\\$")) {
                i += 2;
                escaped = false;
                continue;
            }
            const auto math = inline_math_at(row, i);
            if (math.delimiter) {
                i = math.end + math.delimiter;
                escaped = false;
                continue;
            }
        }
        escaped = row[i] == '\\' && !escaped;
        ++i;
    }
    return row.npos;
}

inline size_t pipe_count(std::string_view row, bool source = false) {
    size_t count = 0, start = 0;
    while (start < row.size()) {
        const auto at = next_pipe(row, start, source);
        if (at == row.npos) {
            throw std::runtime_error("missing closing table delimiter");
        }
        ++count;
        start = at + 1;
    }
    return count;
}

inline std::string pipe_cell(std::string_view cell) {
    std::string result;
    result.reserve(cell.size());
    for (size_t i = 0; i < cell.size(); ++i) {
        if (cell[i] == '\\' && i + 1 < cell.size() && cell[i + 1] == '|') {
            ++i;
        }
        result += cell[i];
    }
    return result;
}
} // namespace typiset
