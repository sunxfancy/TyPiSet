#include "doi.hpp"
#include "compiler_internal.hpp"
#include <typiset/book.hpp>
#include "utf8.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace typiset {
namespace {
void validate_source(const Document& doc) {
    // Bound source data before asking the math renderer to allocate paths.
    size_t text_bytes = 0;
    for (const auto& block : doc.blocks) {
        text_bytes += block.text.size();
        if (text_bytes > 8 * 1024 * 1024 || doc.blocks.size() > 100000 ||
            block.text.find('\x01') != std::string::npos) {
            throw std::runtime_error("invalid source block or document too large");
        }
    }
}

void lower_inline_markers(Block& b) {
    if (b.text.find_first_of("\x02\x03\x04\x05\x06\x07\x08") == b.text.npos) {
        return;
    }
    std::string clean;
    int face = 0;
    int begin = 0;
    int link_start = -1;
    std::string target;
    for (size_t i = 0; i < b.text.size(); ++i) {
        char c = b.text[i];
        if (c == 2 && !face && i + 1 < b.text.size()) {
            face = b.text[++i] - '0';
            begin = int(clean.size());
        } else if (c == 3 && face) {
            b.appearance.spans.push_back({begin, int(clean.size()), face});
            face = 0;
        } else if (c == 4 || c == 7) {
            // Target/key markers are independent of inline face changes.
            const auto end = b.text.find(char(c + 1), i + 1);
            if (end == b.text.npos || end <= i + 1 || end - i - 1 > 96) {
                throw std::runtime_error("invalid reference target");
            }
            auto id = b.text.substr(i + 1, end - i - 1);
            if (c == 7) {
                if (!b.component.anchor.empty()) {
                    throw std::runtime_error("multiple block anchors");
                }
                b.component.anchor = std::move(id);
            } else {
                if (link_start >= 0) {
                    throw std::runtime_error("nested link");
                }
                target = std::move(id);
                link_start = int(clean.size());
            }
            i = end;
        } else if (c == 6) {
            if (link_start < 0) {
                throw std::runtime_error("unexpected link end");
            }
            b.links.push_back({link_start, int(clean.size()), std::exchange(target, {})});
            link_start = -1;
        } else {
            clean += c;
        }
    }
    if (link_start >= 0) {
        throw std::runtime_error("unclosed link");
    }
    if (face) {
        throw std::runtime_error("unclosed inline style");
    }
    b.text = std::move(clean);
}
} // namespace

Document compile(std::string markdown,
                 const std::string& script,
                 const Stylesheet& sheet,
                 const std::filesystem::path& root,
                 const std::vector<PackageSource>& packages,
                 const FontPaths& fonts,
                 const FontPaths& bold_fonts,
                 const FontPaths& italic_fonts) {
    return lower_ir(compile_ir(std::move(markdown), script, sheet, packages),
                    root,
                    fonts,
                    bold_fonts,
                    italic_fonts);
}

DocumentIR compile_ir(std::string markdown,
                      const std::string& script,
                      const Stylesheet& sheet,
                      const std::vector<PackageSource>& packages) {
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
    auto ir = transform(markdown, sheet.css, script, packages);
    ir.profiles = sheet.pages;
    validate_ir(ir);
    return ir;
}

Document lower_ir(const DocumentIR& ir,
                  const std::filesystem::path& root,
                  const FontPaths& fonts,
                  const FontPaths& bold_fonts,
                  const FontPaths& italic_fonts) {
    const auto& styles = ir.profiles;
    validate_ir(ir);
    auto doc = parse_markdown(ir, root);
    validate_source(doc);
    prepare_math(doc);
    for (auto& block : doc.blocks) {
        lower_inline_markers(block);
        if (block.role == Role::reference && block.links.empty()) {
            const auto at = block.text.rfind("DOI ");
            if (at != std::string::npos && (at == 0 || block.text[at - 1] == ' ')) {
                auto end = block.text.find(' ', at + 4);
                if (end == std::string::npos) {
                    end = block.text.size();
                }
                if (end > at + 4 && block.text[end - 1] == '.') {
                    --end;
                }
                auto url = "https://doi.org/" + block.text.substr(at + 4, end - at - 4);
                if (doi_link(url)) {
                    block.links.push_back({int(at + 4), int(end), std::move(url)});
                }
            }
        }
    }
    embed_fonts(doc, fonts, bold_fonts, italic_fonts);
    validate(doc);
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
    return doc;
}
} // namespace typiset
