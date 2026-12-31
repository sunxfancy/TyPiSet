#pragma once
#include <typiset/error.hpp>
#include <string_view>
#include <stdexcept>

namespace typiset {
struct InlineMath {
    size_t delimiter = 0;
    size_t end = 0;
};

// Both the Markdown row scanner and the formula renderer must consume
// exactly the same delimiters. Callers handle escaped dollars first.
inline InlineMath inline_math_at(std::string_view s, size_t i) {
    const bool paren = s.substr(i).starts_with("\\(");
    if (!paren && (s[i] != '$' || i + 1 == s.size() || s[i + 1] == ' ')) {
        return {};
    }
    const auto end = s.find(paren ? "\\)" : "$", i + (paren ? 2 : 1));
    if (end == s.npos) {
        if (paren) {
            throw Error(ErrorCode::source, "unclosed inline equation");
        }
        return {};
    }
    return {paren ? 2u : 1u, end};
}
} // namespace typiset
