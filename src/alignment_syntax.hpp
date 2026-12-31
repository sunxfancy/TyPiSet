#pragma once
#include <typiset/error.hpp>
#include "host_grammar.hpp"

namespace typiset::host {
struct Alignment {
    std::string left, right;
    bool numbered = true;
    std::string label;
};

// An explicit marker wins over the first top-level relation. Do not
// mistake matrix tabs, subscripts or escaped delimiters for the row axis.
inline Alignment split_aligned(View input) {
    if (input.size() > 32768 || units(input) > 8192 || input.find('$') != input.npos) {
        throw Error(ErrorCode::argument, "Expected a bare equation up to 8192 characters");
    }
    std::string owned(input);
    View tex = owned;
    constexpr View relations[] = {
        "le",         "leq",           "ge",       "geq",    "lt",       "gt",     "ne",
        "neq",        "approx",        "equiv",    "sim",    "simeq",    "propto", "in",
        "notin",      "subset",        "subseteq", "supset", "supseteq", "to",     "rightarrow",
        "Rightarrow", "Leftrightarrow"};
    bool numbered = true;
    std::string label;
    size_t axis = tex.npos;
    size_t relation = tex.npos;
    int braces = 0;
    int fences = 0;
    std::vector<View> env;
    for (size_t i = 0; i < tex.size();) {
        const size_t start = i;
        const char ch = tex[i++];
        const bool top = !braces && !fences && env.empty();
        if (ch == '\\') {
            if (i == tex.size()) {
                throw Error(ErrorCode::argument, "Incomplete math command");
            }
            if (!letter(tex[i])) {
                ++i;
                continue;
            }
            const auto begin = i;
            while (i < tex.size() && letter(tex[i])) {
                ++i;
            }
            const auto word = tex.substr(begin, i - begin);
            if (word == "notag" || word == "nonumber") {
                if (!top || !numbered) {
                    throw Error(ErrorCode::argument, "Number suppression must end an aligned row");
                }
                numbered = false;
                owned.erase(start, i - start);
                tex = owned;
                i = 0;
                axis = tex.npos;
                relation = tex.npos;
                braces = 0;
                fences = 0;
                env.clear();
                continue;
            }
            if (word == "label") {
                auto open = tex.find_first_not_of(" \t\r\n", i);
                if (!top || open == tex.npos || tex[open] != '{') {
                    throw Error(ErrorCode::argument, "Expected a trailing equation label");
                }
                auto close = tex.find('}', open + 1);
                if (close == tex.npos) {
                    throw Error(ErrorCode::argument, "Expected a trailing equation label");
                }
                auto a = tex.find_first_not_of(" \t\r\n", open + 1);
                auto b = tex.find_last_not_of(" \t\r\n", close - 1);
                if (a > b || b - a >= 96) {
                    throw Error(ErrorCode::argument, "Invalid equation label length");
                }
                if (!label.empty()) {
                    throw Error(ErrorCode::argument, "Expected a trailing equation label");
                }
                label = std::string(tex.substr(a, b - a + 1));
                if (label.find_first_not_of(
                        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_:.-") !=
                    std::string::npos) {
                    throw Error(ErrorCode::argument, "Invalid equation label");
                }
                owned.erase(start, close + 1 - start);
                tex = owned;
                i = 0;
                axis = tex.npos;
                relation = tex.npos;
                braces = 0;
                fences = 0;
                env.clear();
                continue;
            }
            if (word == "tag") {
                throw Error(ErrorCode::argument, "Use a leading #id for row references");
            }
            if (word == "begin" || word == "end") {
                while (i < tex.size() && (tex[i] == ' ' || tex[i] == '\t')) {
                    ++i;
                }
                if (i == tex.size() || tex[i++] != '{') {
                    throw Error(ErrorCode::argument, "Expected math environment");
                }
                const auto end = tex.find('}', i);
                if (end == tex.npos || end == i) {
                    throw Error(ErrorCode::argument, "Expected math environment");
                }
                const auto name = tex.substr(i, end - i);
                if (word == "begin") {
                    env.push_back(name);
                } else {
                    if (env.empty() || env.back() != name) {
                        throw Error(ErrorCode::argument, "Mismatched math environment");
                    }
                    env.pop_back();
                }
                i = end + 1;
            } else if (word == "left") {
                ++fences;
            } else if (word == "right") {
                if (--fences < 0) {
                    throw Error(ErrorCode::argument, "Unexpected right delimiter");
                }
            } else if (top && relation == tex.npos &&
                       std::ranges::find(relations, word) != std::end(relations)) {
                relation = start;
            }
        } else if (ch == '{') {
            ++braces;
        } else if (ch == '}') {
            if (--braces < 0) {
                throw Error(ErrorCode::argument, "Unexpected closing brace");
            }
        } else if (top && ch == '&') {
            if (axis != tex.npos) {
                throw Error(ErrorCode::argument, "Use only one alignment point per row");
            }
            axis = start;
        } else if (top && relation == tex.npos && (ch == '=' || ch == '<' || ch == '>')) {
            relation = start;
        }
    }
    if (braces || fences || !env.empty()) {
        throw Error(ErrorCode::argument, "Unclosed math group");
    }
    const auto split = axis == tex.npos ? relation : axis;
    if (split == tex.npos) {
        throw Error(ErrorCode::argument, "Expected a relation or an explicit & alignment point");
    }
    auto trimmed = [](View v) {
        const auto first = v.find_first_not_of(" \t\r\n");
        return first == v.npos
                   ? std::string{}
                   : std::string(v.substr(first, v.find_last_not_of(" \t\r\n") - first + 1));
    };
    Alignment result{trimmed(tex.substr(0, split)),
                     trimmed(tex.substr(split + (axis != tex.npos))),
                     numbered,
                     label};
    if ((result.left.empty() && axis == tex.npos) || result.right.empty() || result.right == "=" ||
        result.right == "<" || result.right == ">" ||
        (result.right.starts_with('\\') &&
         std::ranges::find(relations, View(result.right).substr(1)) != std::end(relations))) {
        throw Error(ErrorCode::argument, "Expected both sides of the equation");
    }
    return result;
}

} // namespace typiset::host
