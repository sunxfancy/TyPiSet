#include "compiler_internal.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace typiset {
namespace {
void validate_tree(const DocumentIR& ir) {
    if (ir.nodes.empty() || ir.nodes.size() > 200000 || ir.nodes[0].tag != "document" ||
        ir.nodes[0].parent || ir.flow.size() > 200000) {
        throw std::runtime_error("invalid IR root or count");
    }
    std::vector<bool> seen(ir.nodes.size());
    seen[0] = true;
    size_t count = 0;
    for (size_t i = 0; i < ir.nodes.size(); ++i) {
        const auto& node = ir.nodes[i];
        count += node.css.rules.size();
        if (!seen[i] || node.tag.empty() || node.css.rules.size() > 256 || count > 262144) {
            throw std::runtime_error("invalid IR node or rule count");
        }
        node.css.validate_style();
        for (auto child : node.children) {
            if (child <= i || child >= seen.size() || seen[child] || ir.nodes[child].parent != i) {
                throw std::runtime_error("invalid IR child");
            }
            seen[child] = true;
        }
    }
    size_t remaining = 16 * 1024 * 1024;
    for (const auto& line : ir.flow) {
        if (line.node >= ir.nodes.size() || ir.nodes[line.node].inline_element) {
            throw std::runtime_error("invalid IR flow node");
        }
        for (const auto* part : {&line.prefix, &line.content(ir.nodes)}) {
            if (part->size() > remaining || part->find_first_of("\r\n") != part->npos ||
                part->find('\0') != part->npos) {
                throw std::runtime_error("invalid IR flow content");
            }
            remaining -= part->size();
        }
    }
}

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
    validate_tree(ir);
    return ir;
}

Document lower_ir(const DocumentIR& ir,
                  const std::filesystem::path& root,
                  const FontPaths& fonts,
                  const FontPaths& bold_fonts,
                  const FontPaths& italic_fonts) {
    const auto& styles = ir.profiles;
    validate_tree(ir);
    auto doc = parse_markdown(ir, root);
    validate_source(doc);
    prepare_math(doc);
    for (auto& block : doc.blocks) {
        lower_inline_markers(block);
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
