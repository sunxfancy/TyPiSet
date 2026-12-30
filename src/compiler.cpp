#include "incremental.hpp"
#include "doi.hpp"
#include "compiler_internal.hpp"
#include <typiset/book.hpp>
#include "utf8.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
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

// Math has already been isolated. Insert the same internal target markers as
// normal references, so all offsets are computed once after replacements.
void lower_footnotes(Document& doc) {
    if (!doc.article) {
        return;
    }

    struct Note {
        size_t index;
        int number = 0;
    };

    std::map<std::string, Note> definitions;
    auto eligible = [](const Block& b) {
        return (b.role == Role::normal || b.role == Role::author || b.role == Role::abstract) && !b.level &&
               b.component.command.empty();
    };
    auto key = [](const std::string& text, size_t start, size_t end) {
        if (end == std::string::npos || end <= start || end - start > 90) {
            throw std::runtime_error("invalid footnote identifier");
        }
        auto id = text.substr(start, end - start);
        if (id.find_first_not_of(
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-") != id.npos) {
            throw std::runtime_error("invalid footnote identifier");
        }
        return id;
    };
    for (size_t i = 0; i < doc.blocks.size(); ++i) {
        auto& b = doc.blocks[i];
        if (!eligible(b) || !b.text.starts_with("[^")) {
            continue;
        }
        auto close = b.text.find(']');
        if (close == b.text.npos || b.text.compare(close, 2, "]:") != 0) {
            continue;
        }
        auto id = key(b.text, 2, close);
        auto body = b.text.find_first_not_of(" \t", close + 2);
        if (body == b.text.npos || body == close + 2) {
            throw std::runtime_error("expected footnote text");
        }
        if (b.text.find("[^", body) != b.text.npos) {
            throw std::runtime_error("nested footnote or missing blank line");
        }
        if (!definitions.emplace(id, Note{i}).second) {
            throw std::runtime_error("duplicate footnote " + id);
        }
        b.role = Role::footnote;
        b.component.anchor = "fn:" + id;
        b.text.erase(0, body);
    }
    int count = 0;
    for (auto& b : doc.blocks) {
        if (!eligible(b) && !(b.role == Role::normal && b.level >= 2 && b.component.command.empty()) &&
            !(b.role == Role::figure && !b.component.panelCount)) {
            continue;
        }
        auto start = b.text.find("[^");
        if (start == b.text.npos) {
            continue;
        }
        std::string result;
        size_t cursor = 0;
        while (start != b.text.npos) {
            auto end = b.text.find(']', start + 2);
            auto id = key(b.text, start + 2, end);
            auto pos = definitions.find(id);
            if (pos == definitions.end()) {
                throw std::runtime_error("undefined footnote " + id);
            }
            auto& info = pos->second;
            if (!info.number) {
                info.number = ++count;
            }
            result.append(b.text, cursor, start - cursor);
            result += "\x04"
                      "fn:" +
                      id + "\x05[" + std::to_string(info.number) + "]\x06";
            if (result.size() > 16 * 1024 * 1024) {
                throw std::runtime_error("too many footnote references");
            }
            cursor = end + 1;
            start = b.text.find("[^", cursor);
        }
        result.append(b.text, cursor);
        b.text = std::move(result);
    }
    for (const auto& [id, info] : definitions) {
        if (!info.number) {
            throw std::runtime_error("unreferenced footnote " + id);
        }
        auto& b = doc.blocks[info.index];
        b.text = "[" + std::to_string(info.number) + "] " + b.text;
    }
}

// Preserve byte offsets for wrapped and shaped link rectangles. Do not
// guess bare identifiers without a DOI label, or turn arbitrary text into URLs.
void link_reference(Block& block) {
    const std::string_view text = block.text;
    bool expect_doi = false;
    for (size_t pos = 0; pos < text.size();) {
        const auto start = text.find_first_not_of(" \t", pos);
        if (start == text.npos) {
            break;
        }
        pos = std::min(text.size(), text.find_first_of(" \t", start));
        auto token = text.substr(start, pos - start);
        if (token.ends_with('.') || token.ends_with(',') || token.ends_with(';')) {
            token.remove_suffix(1);
        }
        if (token.starts_with('(') && token.ends_with(')')) {
            token.remove_prefix(1);
            token.remove_suffix(1);
        }
        size_t offset = static_cast<size_t>(token.data() - text.data());
        if (token.starts_with("DOI:") || token.starts_with("doi:")) {
            offset += 4;
            token.remove_prefix(4);
            expect_doi = true;
            if (token.empty()) {
                continue;
            }
        }
        if (token == "DOI" || token == "doi") {
            expect_doi = true;
            continue;
        }
        const bool short_form = expect_doi && token.starts_with("10.");
        expect_doi = false;
        if (token.size() > max_reference_url_bytes ||
            (!short_form && !token.starts_with("https://"))) {
            continue;
        }
        auto url = short_form ? "https://doi.org/" + std::string(token) : std::string(token);
        if (bibliography_url(url)) {
            block.links.push_back({int(offset), int(offset + token.size()), std::move(url)});
        }
    }
}

void lower_inline_markers(Block& b) {
    if (b.text.find_first_of("\x02\x03\x04\x05\x06\x07\x08\x11\x12\x7f") == b.text.npos) {
        return;
    }
    std::string clean;
    int face = -1;
    int begin = 0;
    int span_color = -1;
    int span_decoration = 0;
    int link_start = -1;
    std::string target;
    for (size_t i = 0; i < b.text.size(); ++i) {
        char c = b.text[i];
        if (c == 2 && face < 0 && i + 1 < b.text.size()) {
            face = b.text[++i] - '0';
            begin = int(clean.size());
        } else if (c == 3 && face >= 0) {
            b.appearance.spans.push_back({begin, int(clean.size()), face, span_color, span_decoration});
            face = -1;
            span_color = -1;
            span_decoration = 0;
        } else if (c == 0x11 && face < 0 && i + 8 < b.text.size()) {
            face = b.text[++i] - '0';
            const auto hex = b.text.substr(i + 1, 6);
            i += 7;
            span_decoration = b.text[i] - '0';
            span_color = hex == "------" ? -1 : std::stoi(hex, nullptr, 16);
            begin = int(clean.size());
        } else if (c == 0x12 && face >= 0) {
            b.appearance.spans.push_back({begin, int(clean.size()), face, span_color, span_decoration});
            face = -1;
            span_color = -1;
            span_decoration = 0;
        } else if (c == 0x7f && i + 1 < b.text.size()) {
            const char mark = b.text[++i];
            if (mark == 'F') {
                b.appearance.face = 1;
            } else if (mark == 'K' && face < 0) {
                face = 4;
                begin = int(clean.size());
            } else if (mark == 'E' && face < 0) {
                face = 2;
                begin = int(clean.size());
            } else if (mark == 'C' && face < 0) {
                face = 3;
                begin = int(clean.size());
            } else if ((mark == 'k' || mark == 'e' || mark == 'c') && face >= 0) {
                if (int(clean.size()) > begin) {
                    b.appearance.spans.push_back({begin, int(clean.size()), face});
                }
                face = -1;
            } else {
                throw std::runtime_error("invalid listing highlight marker");
            }
        } else if (c == 4 || c == 7) {
            // Target/key markers are independent of inline face changes.
            const auto end = b.text.find(char(c + 1), i + 1);
            if (end == b.text.npos || end <= i + 1 || end - i - 1 > max_reference_url_bytes) {
                throw std::runtime_error("invalid reference target");
            }
            auto id = b.text.substr(i + 1, end - i - 1);
            if (id.size() > 96 || id.starts_with("https://")) {
                if (c != 4 || !reference_url(id)) {
                    throw std::runtime_error("invalid reference target");
                }
            }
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
    if (face >= 0) {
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
                 const FontPaths& italic_fonts,
                 const FontPaths& bold_italic_fonts) {
    typiset::set_manuscript_root(root);
    return lower_ir(compile_ir(std::move(markdown), script, sheet, packages, root),
                    root,
                    fonts,
                    bold_fonts,
                    italic_fonts,
                    bold_italic_fonts);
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

static DocumentIR compile_source(SourceCache* cache,
                                 std::string markdown,
                                 const std::string& script,
                                 const Stylesheet& sheet,
                                 const std::vector<PackageSource>& packages,
                                 const std::filesystem::path& root) {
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
    if (cache) {
        // Exclude package commands and file imports that can read other inputs.
        std::string_view lines = markdown;
        while (!lines.empty()) {
            auto line = take_line(lines);
            if (line.find('@') != line.npos && line != "@article" &&
                !line.starts_with("@article ") &&
                !line.starts_with("@page ") && !line.starts_with("@author ") &&
                !line.starts_with("@affiliation ")) {
                *cache = {};
                cache = nullptr;
                break;
            }
        }
    }
    if (cache && cache->css == sheet.css && patch_prose(*cache, markdown)) {
        cache->ir.profiles = sheet.pages;
        cache->source = std::move(markdown);
        cache->reused = true;
        validate_ir(cache->ir);
        return cache->ir;
    }
    SourceCache next;
    auto ir = transform(markdown, sheet.css, script, packages, root, cache ? &next : nullptr);
    ir.profiles = sheet.pages;
    validate_ir(ir);
    if (cache) {
        next.css = sheet.css;
        next.source = std::move(markdown);
        next.ir = ir;
        *cache = std::move(next);
    }
    return ir;
}

DocumentIR compile_ir(std::string markdown,
                      const std::string& script,
                      const Stylesheet& sheet,
                      const std::vector<PackageSource>& packages,
                      const std::filesystem::path& root) {
    return compile_source(nullptr, std::move(markdown), script, sheet, packages, root);
}

DocumentIR incremental_ir(std::string markdown, SourceCache& cache,
                          const std::filesystem::path& root, const Stylesheet& sheet) {
    return compile_source(&cache, std::move(markdown), {}, sheet, {}, root);
}

static Document lower_impl(CompileCache* cache,
                           const DocumentIR& ir,
                           const std::filesystem::path& root,
                           const FontPaths& fonts,
                           const FontPaths& bold_fonts,
                           const FontPaths& italic_fonts,
                           const FontPaths& bold_italic_fonts) {
    const auto& styles = ir.profiles;
    validate_ir(ir);
    auto doc = parse_markdown(ir, root);
    validate_source(doc);
    CompileCache next;
    prepare_math(doc, cache, next);
    lower_footnotes(doc);
    for (auto& block : doc.blocks) {
        lower_inline_markers(block);
        if (block.role == Role::reference) {
            const auto existing = block.links.size();
            link_reference(block);
            if (existing && block.links.size() > existing) {
                std::inplace_merge(
                    block.links.begin(),
                    block.links.begin() + static_cast<std::ptrdiff_t>(existing),
                    block.links.end(),
                    [](const LinkSpan& a, const LinkSpan& b) { return a.start < b.start; });
            }
        }
    }
    run_in_paper_headings(doc);
    embed_fonts(doc, fonts, bold_fonts, italic_fonts, bold_italic_fonts);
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
    if (cache) {
        cache->paragraphs = std::move(next.paragraphs);
        cache->formulas = std::move(next.formulas);
        cache->reused_paragraphs = next.reused_paragraphs;
        cache->reused_formulas = next.reused_formulas;
    }
    return doc;
}

Document lower_ir(const DocumentIR& ir,
                  const std::filesystem::path& root,
                  const FontPaths& fonts,
                  const FontPaths& bold_fonts,
                  const FontPaths& italic_fonts,
                  const FontPaths& bold_italic_fonts) {
    return lower_impl(nullptr, ir, root, fonts, bold_fonts, italic_fonts, bold_italic_fonts);
}

Document lower_incremental(const DocumentIR& ir,
                           CompileCache& cache,
                           const std::filesystem::path& root,
                           const FontPaths& fonts,
                           const FontPaths& bold_fonts,
                           const FontPaths& italic_fonts,
                           const FontPaths& bold_italic_fonts) {
    return lower_impl(&cache, ir, root, fonts, bold_fonts, italic_fonts, bold_italic_fonts);
}
} // namespace typiset
