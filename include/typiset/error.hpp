#pragma once
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace typiset {
enum class ErrorCode {
    source,
    encoding,
    syntax,
    script,
    bibliography,
    style,
    math,
    link,
    font,
    ir,
    document,
    book,
    layout,
    pdf,
    reading,
    argument,
    io,
    limit,
    range,
    internal
};

constexpr std::string_view error_name(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::source:
        return "source";
    case ErrorCode::encoding:
        return "encoding";
    case ErrorCode::syntax:
        return "syntax";
    case ErrorCode::script:
        return "script";
    case ErrorCode::bibliography:
        return "bibliography";
    case ErrorCode::style:
        return "style";
    case ErrorCode::math:
        return "math";
    case ErrorCode::link:
        return "link";
    case ErrorCode::font:
        return "font";
    case ErrorCode::ir:
        return "ir";
    case ErrorCode::document:
        return "document";
    case ErrorCode::book:
        return "book";
    case ErrorCode::layout:
        return "layout";
    case ErrorCode::pdf:
        return "pdf";
    case ErrorCode::reading:
        return "reading";
    case ErrorCode::argument:
        return "argument";
    case ErrorCode::io:
        return "io";
    case ErrorCode::limit:
        return "limit";
    case ErrorCode::range:
        return "range";
    case ErrorCode::internal:
        return "internal";
    }
    return "unknown";
}

// Lines and columns start at one. Byte offsets start at zero.
// A missing coordinate means the producer cannot identify it reliably.
struct SourceLocation {
    std::string source;
    std::optional<std::size_t> line;
    std::optional<std::size_t> column;
    std::optional<std::size_t> byte_offset;
};

enum class Severity { warning, error };

struct Diagnostic {
    ErrorCode code = ErrorCode::internal;
    std::string message;
    SourceLocation location;
    Severity severity = Severity::error;
    std::string suggestion;
};

inline std::string format_diagnostic(const Diagnostic& diagnostic) {
    const auto& where = diagnostic.location;
    std::string text = "[" + std::string(error_name(diagnostic.code)) + "] ";
    if (diagnostic.severity == Severity::warning) {
        text = "warning " + text;
    }
    if (!where.source.empty()) {
        text += where.source + (where.line ? " " : ": ");
    }
    if (where.line) {
        text += "line " + std::to_string(*where.line);
        if (where.column) {
            text += ", column " + std::to_string(*where.column);
        }
        text += ": ";
    } else if (where.byte_offset) {
        text += "byte " + std::to_string(*where.byte_offset) + ": ";
    }
    text += diagnostic.message;
    if (!diagnostic.suggestion.empty()) {
        text += "\n  hint: " + diagnostic.suggestion;
    }
    return text;
}

class Error : public std::runtime_error {
  public:
    explicit Error(Diagnostic diagnostic)
        : std::runtime_error(format_diagnostic(diagnostic)), diagnostic_(std::move(diagnostic)) {}

    Error(ErrorCode code, std::string message, SourceLocation location = {})
        : Error(Diagnostic{code, std::move(message), std::move(location)}) {}

    [[nodiscard]] ErrorCode code() const noexcept {
        return diagnostic_.code;
    }

    [[nodiscard]] const Diagnostic& diagnostic() const& noexcept {
        return diagnostic_;
    }

    const Diagnostic& diagnostic() const&& = delete;

    [[nodiscard]] Diagnostic diagnostic() && noexcept {
        return std::move(diagnostic_);
    }

  private:
    Diagnostic diagnostic_;
};
} // namespace typiset
