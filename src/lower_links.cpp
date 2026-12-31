#include <typiset/error.hpp>
#include "compiler_internal.hpp"
#include "doi.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>

namespace typiset {
namespace {
// Math has already been isolated. Insert the same internal target markers as
// normal references, so all offsets are computed once after replacements.
void lower_footnotes(Document& doc, Diagnostics& diagnostics) {
    if (!doc.article) {
        return;
    }

    struct Note {
        size_t index;
        int number = 0;
    };

    std::map<std::string, Note> definitions;
    auto eligible = [](const Block& b) {
        return (b.role == Role::normal || b.role == Role::author) && !b.level &&
               b.component.command.empty();
    };
    auto key = [](const std::string& text, size_t start, size_t end) {
        if (end == std::string::npos || end <= start || end - start > 90) {
            throw Error(ErrorCode::link, "invalid footnote identifier");
        }
        auto id = text.substr(start, end - start);
        if (id.find_first_not_of(
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-") != id.npos) {
            throw Error(ErrorCode::link, "invalid footnote identifier");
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
            throw Error(ErrorCode::link, "expected footnote text");
        }
        if (b.text.find("[^", body) != b.text.npos) {
            throw Error(ErrorCode::link, "nested footnote or missing blank line");
        }
        if (!definitions.emplace(id, Note{i}).second) {
            throw Error(ErrorCode::link, "duplicate footnote " + id);
        }
        b.role = Role::footnote;
        b.component.anchor = "fn:" + id;
        b.text.erase(0, body);
    }
    int count = 0;
    for (auto& b : doc.blocks) {
        if (!eligible(b)) {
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
                diagnostics.add({ErrorCode::link,
                                 "undefined footnote " + id,
                                 {},
                                 Severity::error,
                                 "Define [^" + id + "]: followed by the note text."});
                start = b.text.find("[^", end + 1);
                continue;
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
                throw Error(ErrorCode::link, "too many footnote references");
            }
            cursor = end + 1;
            start = b.text.find("[^", cursor);
        }
        result.append(b.text, cursor);
        b.text = std::move(result);
    }
    for (const auto& [id, info] : definitions) {
        if (!info.number) {
            diagnostics.add({ErrorCode::link,
                             "unreferenced footnote " + id,
                             {},
                             Severity::error,
                             "Reference [^" + id + "] in the article or remove its definition."});
            continue;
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
        if (token.size() > kMaxReferenceUrlBytes ||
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
            b.appearance.spans.push_back(
                {begin, int(clean.size()), face, span_color, span_decoration});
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
            b.appearance.spans.push_back(
                {begin, int(clean.size()), face, span_color, span_decoration});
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
                throw Error(ErrorCode::link, "invalid listing highlight marker");
            }
        } else if (c == 4 || c == 7) {
            // Target/key markers are independent of inline face changes.
            const auto end = b.text.find(char(c + 1), i + 1);
            if (end == b.text.npos || end <= i + 1 || end - i - 1 > kMaxReferenceUrlBytes) {
                throw Error(ErrorCode::link, "invalid reference target");
            }
            auto id = b.text.substr(i + 1, end - i - 1);
            if (id.size() > 96 || id.starts_with("https://")) {
                if (c != 4 || !reference_url(id)) {
                    throw Error(ErrorCode::link, "invalid reference target");
                }
            }
            if (c == 7) {
                if (!b.component.anchor.empty()) {
                    throw Error(ErrorCode::link, "multiple block anchors");
                }
                b.component.anchor = std::move(id);
            } else {
                if (link_start >= 0) {
                    throw Error(ErrorCode::link, "nested link");
                }
                target = std::move(id);
                link_start = int(clean.size());
            }
            i = end;
        } else if (c == 6) {
            if (link_start < 0) {
                throw Error(ErrorCode::link, "unexpected link end");
            }
            b.links.push_back({link_start, int(clean.size()), std::exchange(target, {})});
            link_start = -1;
        } else {
            clean += c;
        }
    }
    if (link_start >= 0) {
        throw Error(ErrorCode::link, "unclosed link");
    }
    if (face >= 0) {
        throw Error(ErrorCode::link, "unclosed inline style");
    }
    b.text = std::move(clean);
}
} // namespace

void lower_links(Document& doc, Diagnostics& diagnostics) {
    lower_footnotes(doc, diagnostics);
    if (diagnostics.failed()) {
        return;
    }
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
}
} // namespace typiset
