#include "document_limits.hpp"
#include "compiler_internal.hpp"
#include <typiset/book.hpp>
#include "utf8.hpp"
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace typiset {
// Only the explicit legacy setter changes the per-thread default.
static thread_local std::filesystem::path default_root;

void set_manuscript_root(const std::filesystem::path& root) {
    default_root = root;
}

namespace {
void validate_source(const Document& doc) {
    // Bound source data before asking the math renderer to allocate paths.
    size_t text_bytes = 0;
    for (const auto& block : doc.blocks) {
        text_bytes += block.text.size();
        if (text_bytes > limits::kTextBytes || doc.blocks.size() > limits::kBlocks ||
            block.text.find('\x01') != std::string::npos) {
            throw std::runtime_error("invalid source block or document too large");
        }
    }
}

void normalize_source(std::string& markdown) {
    if (markdown.starts_with("\xef\xbb\xbf")) {
        markdown.erase(0, 3);
    }
    if (markdown.size() > 16 * 1024 * 1024) {
        throw std::runtime_error("source exceeds 16 MiB");
    }
    for (size_t pos = 0; pos < markdown.size();) {
        next_utf8(markdown, pos);
    }
    // Collapse CRLF and bare CR without touching whitespace inside a DSL body.
    size_t written = 0;
    size_t line = 1;
    for (size_t i = 0; i < markdown.size(); ++i) {
        char c = markdown[i];
        if (c == '\r') {
            if (i + 1 < markdown.size() && markdown[i + 1] == '\n') {
                ++i;
            }
            c = '\n';
        }
        if (c == '\n') {
            if (++line > 200000) {
                throw std::runtime_error("too many input lines");
            }
        } else if (static_cast<unsigned char>(c) < 32 && c != '\t') {
            throw std::runtime_error("line " + std::to_string(line) + ": reserved input character");
        }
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

DocumentIR build_ir(std::string markdown,
                    const std::string& script,
                    const Stylesheet& sheet,
                    const std::vector<PackageSource>& packages,
                    const std::filesystem::path& root) {
    normalize_source(markdown);
    auto ir = transform(markdown, sheet.css, script, packages, root);
    ir.profiles = sheet.pages;
    validate_ir(ir);
    return ir;
}

Document
lower_validated(const DocumentIR& ir, const std::filesystem::path& root, FontSources fonts) {
    auto doc = parse_markdown(ir, root);
    validate_source(doc);
    prepare_math(doc);
    lower_links(doc);
    run_in_paper_headings(doc);
    embed_fonts(doc, fonts);
    validate(doc);
    apply_profiles(doc, ir.profiles);
    return doc;
}
} // namespace

Compilation compile_snapshot(std::string markdown,
                             const std::string& script,
                             const Stylesheet& sheet,
                             const std::vector<PackageSource>& packages,
                             const std::filesystem::path& root,
                             FontSources fonts) {
    // A full build has a single explicit root for scripts and embedded resources.
    // Only the standalone compile_ir API consults the legacy thread default.
    auto ir = build_ir(std::move(markdown), script, sheet, packages, root);
    auto document = lower_validated(ir, root, fonts);
    return {std::move(ir), std::move(document)};
}

Document compile(std::string markdown,
                 const std::string& script,
                 const Stylesheet& sheet,
                 const std::filesystem::path& root,
                 const std::vector<PackageSource>& packages,
                 const FontPaths& fonts,
                 const FontPaths& bold_fonts,
                 const FontPaths& italic_fonts,
                 const FontPaths& bold_italic_fonts) {
    return compile_snapshot(std::move(markdown),
                            script,
                            sheet,
                            packages,
                            root,
                            {fonts, bold_fonts, italic_fonts, bold_italic_fonts})
        .document;
}

DocumentIR compile_ir(std::string markdown,
                      const std::string& script,
                      const Stylesheet& sheet,
                      const std::vector<PackageSource>& packages,
                      const std::filesystem::path& root) {
    return build_ir(
        std::move(markdown), script, sheet, packages, root.empty() ? default_root : root);
}

Document lower_ir(const DocumentIR& ir,
                  const std::filesystem::path& root,
                  const FontPaths& fonts,
                  const FontPaths& bold_fonts,
                  const FontPaths& italic_fonts,
                  const FontPaths& bold_italic_fonts) {
    validate_ir(ir);
    return lower_validated(ir, root, {fonts, bold_fonts, italic_fonts, bold_italic_fonts});
}
} // namespace typiset
