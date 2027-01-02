#include <typiset/error.hpp>
#include "document_limits.hpp"
#include "incremental.hpp"
#include "compiler_internal.hpp"
#include <typiset/book.hpp>
#include "utf8.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace typiset {
void Diagnostics::add(Diagnostic diagnostic) {
    if (diagnostic.severity == Severity::warning) {
        if (!output_ || warnings_ > 20) {
            return;
        }
        if (++warnings_ > 20) {
            output_->push_back(
                {ErrorCode::limit, "additional warnings suppressed", {}, Severity::warning, {}});
            return;
        }
    } else {
        if (!output_) {
            throw Error(std::move(diagnostic));
        }
        if (errors_ >= 100) {
            throw Error(ErrorCode::limit, "stopped after 100 errors");
        }
        ++errors_;
    }
    output_->push_back(std::move(diagnostic));
}

namespace {
void validate_source(const Document& doc) {
    // Bound source data before asking the math renderer to allocate paths.
    size_t text_bytes = 0;
    for (const auto& block : doc.blocks) {
        text_bytes += block.text.size();
        if (text_bytes > limits::kTextBytes || doc.blocks.size() > limits::kBlocks ||
            block.text.find('\x01') != std::string::npos) {
            throw Error(ErrorCode::source, "invalid source block or document too large");
        }
    }
}

void normalize_source(std::string& markdown, Diagnostics& diagnostics) {
    if (markdown.starts_with("\xef\xbb\xbf")) {
        markdown.erase(0, 3);
    }
    if (markdown.size() > 16 * 1024 * 1024) {
        throw Error(ErrorCode::limit, "source exceeds 16 MiB");
    }
    // Collapse CRLF and bare CR without touching whitespace inside a DSL body.
    size_t written = 0;
    size_t line = 1;
    size_t column = 1;
    for (size_t i = 0; i < markdown.size();) {
        const size_t start = i;
        const char first = markdown[i];
        if (static_cast<unsigned char>(first) >= 128) {
            try {
                next_utf8(markdown, i);
            } catch (const typiset::Error& error) {
                diagnostics.add({error.code(),
                                 error.diagnostic().message,
                                 {.line = line, .column = column, .byte_offset = start},
                                 Severity::error,
                                 "Save the manuscript as UTF-8."});
                // A malformed continuation can be the start of the next line.
                i = start + 1;
                while (i < markdown.size() &&
                       (static_cast<unsigned char>(markdown[i]) & 0xc0) == 0x80) {
                    ++i;
                }
                ++column;
                continue;
            }
            if (i - start == 3 && markdown.compare(start, 3, "\xef\xbb\xbf") == 0) {
                diagnostics.add({ErrorCode::source,
                                 "embedded byte order mark",
                                 {.line = line, .column = column, .byte_offset = start},
                                 Severity::warning,
                                 "Remove the invisible mark if it was pasted by mistake."});
            }
            for (size_t j = start; j < i; ++j) {
                markdown[written++] = markdown[j];
            }
            ++column;
            continue;
        }
        char c = markdown[i++];
        if (c == '\r') {
            if (i < markdown.size() && markdown[i] == '\n') {
                ++i;
            }
            c = '\n';
        }
        if (c == '\n') {
            if (++line > 200000) {
                throw Error(ErrorCode::limit,
                            "too many input lines",
                            {.line = line, .column = 1, .byte_offset = i});
            }
        } else if (static_cast<unsigned char>(c) < 32 && c != '\t') {
            diagnostics.add({ErrorCode::source,
                             "reserved input character",
                             {.line = line, .column = column, .byte_offset = start},
                             Severity::error,
                             "Remove the control character or replace it with a space."});
        }
        column = c == '\n' ? 1 : column + 1;
        markdown[written++] = c;
    }
    markdown.resize(written);
}

void apply_profiles(Document& doc, const std::vector<Profile>& styles) {
    if (!styles.empty()) {
        // A stylesheet replaces a complete matching Markdown profile.
        std::erase_if(doc.profiles, [&](const Profile& original) {
            for (auto& p : styles) {
                if (original.target == p.target) {
                    return true;
                }
            }
            return false;
        });
        doc.profiles.insert(doc.profiles.end(), styles.begin(), styles.end());
        validate(doc);
    }
}

void check_headings(const Document& doc, Diagnostics& diagnostics) {
    int previous = 0;
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        const auto& block = doc.blocks[i];
        if (block.level <= 0) {
            continue;
        }
        if (previous > 0 && block.level > previous + 1) {
            diagnostics.add({ErrorCode::source,
                             "heading in block " + std::to_string(i + 1) + " skips from level " +
                                 std::to_string(previous) + " to " + std::to_string(block.level),
                             {},
                             Severity::warning,
                             "Use heading level " + std::to_string(previous + 1) +
                                 " or insert an intermediate heading."});
        }
        previous = block.level;
    }
}

Document lower_validated(const DocumentIR& ir,
                         const CompileOptions& options,
                         Diagnostics& diagnostics,
                         CompileCache* cache = nullptr) {
    auto doc = parse_markdown(ir, options.root);
    validate_source(doc);
    CompileCache next;
    prepare_math(doc, diagnostics, cache, next, options.math_budget_mib);
    lower_links(doc, diagnostics);
    if (diagnostics.failed()) {
        return {};
    }
    if (diagnostics.collecting()) {
        check_headings(doc, diagnostics);
    }
    run_in_paper_headings(doc);
    embed_fonts(doc, options.fonts);
    validate(doc);
    apply_profiles(doc, ir.profiles);
    if (cache) {
        cache->paragraphs = std::move(next.paragraphs);
        cache->formulas = std::move(next.formulas);
        cache->reused_paragraphs = next.reused_paragraphs;
        cache->reused_formulas = next.reused_formulas;
    }

    return doc;
}

// A plain line cannot introduce markup, list markers, references or commands.
// Keep the first character alphabetic to preserve block classification.
static bool plain_prose(std::string_view line) {
    if (line.empty() || line.back() == ' ') {
        return false;
    }
    for (size_t i = 0; i < line.size();) {
        const bool first = i == 0;
        const auto cp = next_utf8(line, i);
        if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') ||
            (cp >= 0x4e00 && cp <= 0x9fff)) {
            continue;
        }
        if (first || !(cp == 0x3002 || cp == 0xff0c ||
                       (cp < 128 && std::string_view(" 0123456789.,;:?!").find(char(cp)) !=
                                        std::string_view::npos))) {
            return false;
        }
    }
    return true;
}

static std::string_view take_line(std::string_view& text) {
    auto end = text.find('\n');
    auto line = text.substr(0, end);
    text.remove_prefix(end == text.npos ? text.size() : end + 1);
    return line;
}

static bool patch_prose(SourceCache& cache, std::string_view markdown) {
    if (cache.prose.empty() || cache.source.ends_with('\n') != markdown.ends_with('\n')) {
        return false;
    }
    std::string_view before = cache.source;
    std::vector<std::pair<NodeId, std::string_view>> edits;
    for (unsigned line = 1; !before.empty() || !markdown.empty(); ++line) {
        if (before.empty() || markdown.empty()) {
            return false;
        }
        auto old = take_line(before);
        auto text = take_line(markdown);
        if (old == text) {
            continue;
        }
        auto hit = cache.prose.find(line);
        if (hit == cache.prose.end() || cache.ir.nodes.at(hit->second).text != old ||
            !plain_prose(old) || !plain_prose(text)) {
            return false;
        }
        edits.emplace_back(hit->second, text);
    }
    for (auto [node, text] : edits) {
        cache.ir.nodes[node].text = text;
    }
    return true;
}

DocumentIR build_ir(std::string markdown,
                    const CompileOptions& options,
                    Diagnostics& diagnostics,
                    SourceCache* cache = nullptr) {
    normalize_source(markdown, diagnostics);
    if (diagnostics.failed()) {
        return {};
    }
    if (cache) {
        // Exclude package commands and file imports that can read other inputs.
        std::string_view lines = markdown;
        while (!lines.empty()) {
            auto line = take_line(lines);
            if (line.find('@') != line.npos && line != "@article" &&
                !line.starts_with("@article ") && !line.starts_with("@page ") &&
                !line.starts_with("@author ") && !line.starts_with("@affiliation ")) {
                *cache = {};
                cache = nullptr;
                break;
            }
        }
    }
    if (cache && cache->css == options.styles.css && patch_prose(*cache, markdown)) {
        cache->ir.profiles = options.styles.pages;
        cache->source = std::move(markdown);
        cache->reused = true;
        validate_ir(cache->ir);
        return cache->ir;
    }
    SourceCache next;
    auto ir = transform(markdown,
                        options.styles.css,
                        options.script,
                        options.packages,
                        options.root,
                        cache ? &next : nullptr);
    ir.profiles = options.styles.pages;
    validate_ir(ir);
    if (cache) {
        next.css = options.styles.css;
        next.source = std::move(markdown);
        next.ir = ir;
        *cache = std::move(next);
    }
    return ir;
}

} // namespace

CompilationReport compile_report(std::string markdown, const CompileOptions& options) {
    CompilationReport report;
    Diagnostics diagnostics(&report.diagnostics);
    try {
        auto ir = build_ir(std::move(markdown), options, diagnostics);
        if (!diagnostics.failed()) {
            auto document = lower_validated(ir, options, diagnostics);
            if (!diagnostics.failed()) {
                report.result.emplace(std::move(ir), std::move(document));
            }
        }
    } catch (const Error& error) {
        report.diagnostics.push_back(error.diagnostic());
    }
    return report;
}

DocumentIR compile_ir(std::string markdown, const CompileOptions& options) {
    Diagnostics diagnostics;
    return build_ir(std::move(markdown), options, diagnostics);
}

Document lower_ir(const DocumentIR& ir, const CompileOptions& options) {
    validate_ir(ir);
    Diagnostics diagnostics;
    return lower_validated(ir, options, diagnostics);
}

Compilation compile_snapshot(std::string markdown, const CompileOptions& options) {
    auto ir = compile_ir(std::move(markdown), options);
    Diagnostics diagnostics;
    auto document = lower_validated(ir, options, diagnostics);
    return {std::move(ir), std::move(document)};
}

Document compile(std::string markdown, const CompileOptions& options) {
    return compile_snapshot(std::move(markdown), options).document;
}

DocumentIR incremental_ir(std::string markdown,
                          SourceCache& cache,
                          const std::filesystem::path& root,
                          const Stylesheet& sheet) {
    Diagnostics diagnostics;
    return build_ir(std::move(markdown), {.styles = sheet, .root = root}, diagnostics, &cache);
}

Document lower_incremental(const DocumentIR& ir,
                           CompileCache& cache,
                           const std::filesystem::path& root,
                           const FontPaths& fonts,
                           const FontPaths& bold_fonts,
                           const FontPaths& italic_fonts,
                           const FontPaths& bold_italic_fonts) {
    validate_ir(ir);
    Diagnostics diagnostics;
    return lower_validated(
        ir,
        {.root = root, .fonts = {fonts, bold_fonts, italic_fonts, bold_italic_fonts}},
        diagnostics,
        &cache);
}
} // namespace typiset
