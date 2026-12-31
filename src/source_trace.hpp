#pragma once
#include <typiset/reading.hpp>
#include <sstream>

namespace typiset {
// The root attribute is part of the optional book IR. No source text or directory
// paths are copied. Each record covers a half-open range of lowered block bytes.
struct SourceTrace {
    struct Range {
        size_t end;
        unsigned line;
        bool exact;
    };

    std::string file;
    std::map<size_t, std::vector<Range>> blocks;
};

inline void attach_trace(DocumentIR& ir,
                         const Document& doc,
                         std::string_view input,
                         const std::string& file,
                         bool scripted) {
    if (input.starts_with("\xef\xbb\xbf")) {
        input.remove_prefix(3);
    }
    std::vector<std::string_view> lines(1);
    while (!input.empty()) {
        auto n = input.find_first_of("\r\n");
        auto s = input.substr(0, n);
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) {
            s.remove_prefix(1);
        }
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) {
            s.remove_suffix(1);
        }
        lines.push_back(s);
        if (n == input.npos) {
            break;
        }
        input.remove_prefix(n + (input.substr(n, 2) == "\r\n" ? 2 : 1));
    }
    std::ostringstream records;
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        const auto& block = doc.blocks[i];
        unsigned line = block.source_line;
        if (!line || line >= lines.size()) {
            continue;
        }
        size_t start = 0;
        std::string_view text = block.text;
        if (block.component.style == NodeStyle::code && !lines[line].empty() &&
            text.find(lines[line]) != text.npos) {
            records << i << ' ' << text.size() << ' ' << line << " 1\n";
            continue;
        }
        while (start < text.size()) {
            auto raw = line < lines.size() ? lines[line] : std::string_view{};
            if (block.level && line == block.source_line && raw.starts_with('#')) {
                raw.remove_prefix(std::min(raw.size(), raw.find_first_not_of("# ")));
            }
            if (raw.empty() || !text.substr(start).starts_with(raw)) {
                if (scripted) {
                    break;
                }
                records << i << ' ' << text.size() << ' ' << block.source_line << " 0\n";
                break;
            }
            start += raw.size();
            if (start < text.size() && text[start] == ' ') {
                ++start;
            }
            records << i << ' ' << start << ' ' << line++ << " 1\n";
        }
    }
    auto& attrs = ir.nodes.at(0).attributes;
    attrs.emplace_back("typiset-source-file", file);
    attrs.emplace_back("typiset-source-map-v1", records.str());
}

inline SourceTrace read_trace(const std::filesystem::path& path) {
    BookReader book(path);
    SourceTrace trace;
    if (book.node_count()) {
        const auto root = book.node(0);
        for (const auto& [name, value] : root.attributes) {
            if (name == "typiset-source-file") {
                trace.file = value;
            }
            if (name != "typiset-source-map-v1") {
                continue;
            }
            std::istringstream records(value);
            size_t block;
            SourceTrace::Range range{};
            while (records >> block >> range.end >> range.line >> range.exact) {
                auto& entries = trace.blocks[block];
                if ((!entries.empty() && entries.back().end >= range.end) || !range.line) {
                    throw Error(ErrorCode::reading, "invalid source map");
                }
                entries.push_back(range);
            }
        }
    }
    if (trace.file.empty() || trace.blocks.empty()) {
        throw Error(ErrorCode::reading, "no source map in book; rebuild with --trace source");
    }
    return trace;
}
} // namespace typiset
