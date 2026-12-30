#pragma once
#include "utf8.hpp"
#include <algorithm>
#include <charconv>
#include <map>
#include <vector>
#include <stdexcept>
#include <string>
#include <string_view>

namespace typiset::host {
using View = std::string_view;

inline bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

inline bool lower(char c) {
    return c >= 'a' && c <= 'z';
}

inline bool digit(char c) {
    return c >= '0' && c <= '9';
}

inline bool word(char c) {
    return letter(c) || digit(c) || c == '_' || c == '-';
}

inline bool identifier(char c) {
    return word(c) || c == ':' || c == '.';
}

// JS slices use UTF-16 units. Keep byte offsets internally and translate
// only at the module boundary and when reporting a diagnostic.
inline int units(View v) {
    int count = 0;
    for (size_t i = 0; i < v.size();) {
        count += next_utf8(v, i) > 65535 ? 2 : 1;
    }
    return count;
}

inline size_t bytes(View v, int units) {
    size_t i = 0;
    while (units > 0 && i < v.size()) {
        units -= next_utf8(v, i) > 65535 ? 2 : 1;
    }
    if (units != 0) {
        throw std::invalid_argument("invalid UTF-16 offset");
    }
    return i;
}

inline View trim_end(View v) {
    const auto last = v.find_last_not_of(" \t\r\n");
    return last == View::npos ? View{} : v.substr(0, last + 1);
}

struct Cursor {
    View source;
    int line;
    size_t pos = 0;

    bool done() const {
        return pos == source.size();
    }

    char peek() const {
        return done() ? 0 : source[pos];
    }

    bool take(View token) {
        if (!source.substr(pos).starts_with(token)) {
            return false;
        }
        pos += token.size();
        return true;
    }

    [[noreturn]] void fail(const std::string& reason) const {
        throw std::runtime_error("line " + std::to_string(line) + ", column " +
                                 std::to_string(units(source.substr(0, pos)) + 1) + ": " + reason);
    }

    View scan(auto match) {
        const auto start = pos;
        while (!done() && match(peek())) {
            ++pos;
        }
        return source.substr(start, pos - start);
    }

    bool space() {
        return !scan([](char c) { return c == ' ' || c == '\t'; }).empty();
    }

    View command() {
        auto begin = pos;
        if (!lower(peek())) {
            fail("invalid command name");
        }
        scan(word);
        if (take(".")) {
            if (!lower(peek())) {
                fail("invalid command name");
            }
            scan(word);
        }
        const auto name = source.substr(begin, pos - begin);
        if (!done() && !space()) {
            fail("expected whitespace after command");
        }
        return name;
    }

    View quoted() {
        const char q = peek();
        if (q != '"' && q != '\'') {
            fail("expected quoted value");
        }
        ++pos;
        auto value = scan([q](char c) { return c != q; });
        if (done()) {
            fail("unterminated quoted value");
        }
        ++pos;
        return value;
    }

    View xml_name() {
        if (!letter(peek()) && peek() != '_') {
            fail("expected XML name");
        }
        return scan([](char c) { return word(c) || c == ':'; });
    }
};

struct Header {
    View indent, name;
    bool file = false, fence = false;
    int offset = 0;
    std::string args, text;
};

inline Header header(Cursor c) {
    Header h;
    c.space();
    h.indent = c.source.substr(0, c.pos);
    h.fence = c.take(":::");
    if (!h.fence && !c.take("@")) {
        const auto rest = c.source.substr(c.pos);
        const auto hashes = c.scan([](char v) { return v == '#'; });
        if (!hashes.empty() && hashes.size() <= 6 && c.space()) {
            h.text = std::string(hashes) + " " + std::string(trim_end(c.source.substr(c.pos)));
        } else if (rest.starts_with("|") || rest.starts_with("![") || rest.starts_with("$$") ||
                   rest.starts_with("\\[")) {
            h.text = trim_end(rest);
        } else {
            h.text = c.source;
        }
        return h;
    }
    c.space();
    h.name = c.command();
    h.file = !h.fence && h.name == "document";
    if (h.file) {
        h.name = c.command();
    }
    h.offset = units(c.source.substr(0, c.pos));
    h.args = trim_end(c.source.substr(c.pos));
    if (!h.file && !h.fence) {
        if (h.name == "article" && !h.args.empty() && h.args != "zh-CN") {
            bool tag = !h.args.empty() && h.args.size() <= 16;
            for (char ch : h.args) {
                tag = tag && ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                              (ch >= '0' && ch <= '9') || ch == '-');
            }
            if (!tag || (h.args != "de" && h.args != "fr" && h.args != "es" && h.args != "en" &&
                         h.args != "french" && h.args != "francais" && h.args != "german" &&
                         h.args != "spanish" && h.args != "english" && h.args != "japanese" &&
                         h.args != "chinese" && h.args != "american" && h.args != "british" &&
                         h.args != "it" && h.args != "pt" && h.args != "nl" && h.args != "ru" &&
                         h.args != "ar" && h.args != "pl" && h.args != "sv" && h.args != "ca" &&
                         h.args != "cs" && h.args != "da" && h.args != "fi" && h.args != "hu" &&
                         h.args != "tr" && h.args != "ro" && h.args != "nb" && h.args != "no" &&
                         h.args != "uk" && h.args != "el" && h.args != "he" &&
                         h.args != "danish" && h.args != "finnish" && h.args != "hungarian" &&
                         h.args != "turkish" && h.args != "romanian" && h.args != "norwegian" &&
                         h.args != "ukrainian" && h.args != "greek" && h.args != "hebrew" &&
                         h.args != "sk" && h.args != "hr" && h.args != "bg" && h.args != "sl" &&
                         h.args != "lt" && h.args != "lv" && h.args != "et" && h.args != "is" &&
                         h.args != "slovak" && h.args != "croatian" && h.args != "bulgarian" &&
                         h.args != "slovenian" && h.args != "lithuanian" && h.args != "latvian" &&
                         h.args != "estonian" && h.args != "icelandic" &&
                         h.args != "id" && h.args != "vi" && h.args != "ga" && h.args != "cy" &&
                         h.args != "eu" && h.args != "gl" && h.args != "af" && h.args != "sr" &&
                         h.args != "indonesian" && h.args != "vietnamese" && h.args != "irish" &&
                         h.args != "welsh" && h.args != "basque" && h.args != "galician" &&
                         h.args != "afrikaans" && h.args != "serbian" &&
                         h.args != "de-DE" && h.args != "fr-FR" &&
                         h.args != "es-ES" && h.args != "it-IT" && h.args != "pt-BR" &&
                         h.args != "nl-NL" && h.args != "ru-RU" && h.args != "pl-PL" &&
                         h.args != "sv-SE" && h.args != "ca-ES" && h.args != "cs-CZ" &&
                         h.args != "da-DK" && h.args != "fi-FI" && h.args != "hu-HU" &&
                         h.args != "tr-TR" && h.args != "ro-RO" && h.args != "nb-NO" &&
                         h.args != "uk-UA" && h.args != "el-GR" && h.args != "he-IL" &&
                         h.args != "sk-SK" && h.args != "hr-HR" && h.args != "bg-BG" &&
                         h.args != "sl-SI" && h.args != "lt-LT" && h.args != "lv-LV" &&
                         h.args != "et-EE" && h.args != "is-IS" &&
                         h.args != "id-ID" && h.args != "vi-VN" && h.args != "ga-IE" &&
                         h.args != "cy-GB" && h.args != "eu-ES" && h.args != "gl-ES" &&
                         h.args != "af-ZA" && h.args != "sr-RS" &&
                         h.args != "en-GB" &&
                         h.args != "en-US" && h.args != "zh-TW" && h.args != "ja")) {
                c.fail("expected @article [zh-CN]");
            }
        }
        if (h.name == "page") {
            h.args.clear();
            for (std::string key : {"width", "height", "margin", "columns", "size"}) {
                const auto field = c.scan(digit);
                if (field.empty() || (!c.done() && !c.space())) {
                    c.fail("expected unsigned integer for @page " + key);
                }
                int n = 0;
                if (std::from_chars(field.data(), field.data() + field.size(), n).ec !=
                    std::errc{}) {
                    c.fail("@page " + key + " out of range");
                }
                if (!h.args.empty()) {
                    h.args += ' ';
                }
                h.args += field;
            }
            if (!c.done()) {
                c.fail("trailing @page field");
            }
        }
        if (h.name == "ref") {
            const auto at = h.args.find_first_of(" \t");
            if (at != h.args.npos) {
                h.args.replace(at, h.args.find_first_not_of(" \t", at) - at, " ");
            }
        }
    }
    h.text = "@" + std::string(h.name);
    if (!h.args.empty()) {
        h.text += " " + h.args;
    }
    return h;
}

struct Tag {
    View name;
    std::vector<std::pair<std::string, View>> attrs;
    bool close = false, single = false;
};

inline Tag tag(Cursor& c) {
    Tag t;
    const auto begin = c.pos;
    if (!c.take("<")) {
        return t;
    }
    t.close = c.take("/");
    if (!letter(c.peek()) && c.peek() != '_') {
        c.pos = begin;
        return {};
    }
    t.name = c.xml_name();
    while (true) {
        bool spaced = c.space();
        if (c.take(">")) {
            return t;
        }
        if (!t.close && c.take("/>")) {
            t.single = true;
            return t;
        }
        if (!spaced || t.close) {
            c.fail("expected > after " + std::string(t.name));
        }
        const std::string key(c.xml_name());
        if (std::ranges::any_of(t.attrs, [&](const auto& attr) { return attr.first == key; })) {
            c.fail("duplicate attribute " + key);
        }
        if (t.attrs.size() >= 1024) {
            c.fail("too many XML attributes");
        }
        c.space();
        if (!c.take("=")) {
            c.fail("expected = after " + key);
        }
        c.space();
        auto v = c.quoted();
        if (v.find('<') != v.npos) {
            c.fail("unexpected < in attribute");
        }
        t.attrs.emplace_back(key, v);
    }
}

// Emit text, opaque math, inline elements and references in reading order.
enum class Part { prose, math, element, reference };

inline void inline_parts(Cursor c, bool xml, auto emit) {
    size_t from = 0;
    size_t content = 0;
    Tag open;
    const auto s = c.source;
    auto plain = [&](size_t end) {
        if (end > from) {
            emit(Part::prose, s.substr(from, end - from), Tag{});
        }
    };
    while (!c.done()) {
        const auto start = c.pos;
        if (c.take("\\$") || c.take("$$")) {
            continue;
        }
        if (c.take("$") || c.take("\\(")) {
            const View end = s[start] == '$' ? "$" : "\\)";
            auto close = s.find(end, c.pos);
            while (close != s.npos && end == "$" && s[close - 1] == '\\') {
                close = s.find(end, close + 1);
            }
            if (close == s.npos) {
                if (end != "$") {
                    c.fail("unclosed inline equation");
                }
                continue;
            }
            c.pos = close + end.size();
            if (open.name.empty()) {
                plain(start);
                emit(Part::math, s.substr(start, c.pos - start), Tag{});
                from = c.pos;
            }
            continue;
        }
        if (!xml || c.peek() != '<') {
            ++c.pos;
            continue;
        }
        auto t = tag(c);
        if (t.name.empty()) {
            ++c.pos;
            continue;
        }
        if (t.close) {
            if (open.name != t.name) {
                c.fail("mismatched XML close " + std::string(t.name));
            }
            emit(Part::element, s.substr(content, start - content), open);
            open = {};
            from = c.pos;
        } else {
            if (!open.name.empty()) {
                c.fail("nested inline XML is not supported");
            }
            plain(start);
            if (t.name == "ref") {
                auto it = std::ranges::find_if(
                    t.attrs, [](const auto& attr) { return attr.first == "target"; });
                if (!t.single || t.attrs.size() != 1 || it == t.attrs.end() || it->second.empty() ||
                    it->second.size() > 96 || !std::ranges::all_of(it->second, identifier)) {
                    c.fail("expected <ref target=\"id\"/>");
                }
                emit(Part::reference, it->second, t);
                from = c.pos;
            } else {
                if (t.single) {
                    c.fail("empty inline element " + std::string(t.name));
                }
                open = std::move(t);
                content = c.pos;
            }
        }
    }
    if (!open.name.empty()) {
        c.fail("unclosed inline element " + std::string(open.name));
    }
    plain(s.size());
}
} // namespace typiset::host
