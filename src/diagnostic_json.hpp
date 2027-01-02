#pragma once
#include "utf8.hpp"
#include <sstream>

namespace typiset {
inline std::string json_string(std::string_view text) {
    constexpr std::string_view digits = "0123456789abcdef";
    std::string out = "\"";
    for (size_t i = 0; i < text.size();) {
        const auto start = i;
        const auto c = static_cast<unsigned char>(text[i]);
        if (c >= 128) {
            try {
                typiset::next_utf8(text, i);
                out.append(text.substr(start, i - start));
            } catch (const typiset::Error&) {
                out += "\\ufffd";
                i = start + 1;
            }
            continue;
        }
        ++i;
        if (c < 32) {
            out += "\\u00";
            out += digits[c >> 4];
            out += digits[c & 15];
        } else {
            if (c == '"' || c == '\\') {
                out += '\\';
            }
            out += static_cast<char>(c);
        }
    }
    out += '"';
    return out;
}

inline std::string diagnostic_json(const Diagnostic& diagnostic) {
    std::ostringstream out;
    const auto& loc = diagnostic.location;
    out << "{\"code\":" << json_string(typiset::error_name(diagnostic.code))
        << ",\"message\":" << json_string(diagnostic.message);
    out << ",\"severity\":"
        << (diagnostic.severity == typiset::Severity::warning ? "\"warning\"" : "\"error\"");
    if (!diagnostic.suggestion.empty()) {
        out << ",\"suggestion\":" << json_string(diagnostic.suggestion);
    }
    if (!loc.source.empty()) {
        out << ",\"source\":" << json_string(loc.source);
    }
    if (loc.line) {
        out << ",\"line\":" << *loc.line;
    }
    if (loc.column) {
        out << ",\"column\":" << *loc.column;
    }
    if (loc.byte_offset) {
        out << ",\"byte_offset\":" << *loc.byte_offset;
    }
    out << "}";
    return out.str();
}
} // namespace typiset
