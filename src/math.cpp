#include "equation_syntax.hpp"
#include "inline_math.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string_view>
#include "compiler_internal.hpp"

namespace typiset {
namespace {
struct Equation {
    int number;
    Block* block;
};

using Labels = std::map<std::string, Equation>;

std::pair<std::string, size_t> equation_argument(std::string_view text, size_t start) {
    constexpr std::string_view space = " \t\r\n";
    const auto open = text.find_first_not_of(space, start);
    if (open == text.npos || text[open] != '{') {
        throw std::runtime_error("expected equation label in braces");
    }
    const auto begin = text.find_first_not_of(space, open + 1);
    const auto end = text.find_first_not_of(
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:-", begin);
    const auto close = text.find_first_not_of(space, end);
    if (close == text.npos || text[close] != '}' || begin == end) {
        throw std::runtime_error("invalid equation label");
    }
    return {std::string(text.substr(begin, end - begin)), close};
}
} // namespace

void prepare_math(Document& doc) {
    Labels labels;
    auto register_label = [&](const std::string& name, int number, Block& block) {
        if (!labels.emplace(name, Equation{number, &block}).second) {
            throw std::runtime_error("duplicate equation label: " + name);
        }
    };
    int equationNumber = 0;
    std::map<std::pair<bool, std::string>, Formula> cache;
    size_t bytes = 0;
    for (auto& b : doc.blocks) {
        if (b.component.style == NodeStyle::code) {
            continue;
        }
        auto append = [&](const std::string& src, bool display, int number = 0) {
            auto id = std::make_pair(display, src);
            auto found = cache.find(id);
            if (found == cache.end()) {
                found = cache.emplace(id, render_math(src, display).formula).first;
            }
            bytes += found->second.paths.size();
            if (bytes > 12 * 1024 * 1024) {
                throw std::runtime_error("equation data exceeds 12 MiB");
            }
            b.formulas.push_back(found->second);
            b.formulas.back().number = number;
        };
        auto& s = b.text;
        if (b.component.style == NodeStyle::aligned) {
            auto first = s.find('\t');
            auto second = s.find('\t', first + 1);
            if (first == s.npos || second == s.npos ||
                (second == first + 1 && b.component.indent) || second + 1 >= s.size()) {
                throw std::runtime_error("invalid aligned equation");
            }
            int number = std::stoi(s.substr(0, first));
            equationNumber = std::max(equationNumber, number);
            if (!b.component.anchor.empty()) {
                register_label(b.component.anchor, number, b);
            }
            if (second > first + 1) {
                append(s.substr(first + 1, second - first - 1), true);
            }
            append(s.substr(second + 1), true, number);
            s.assign(b.formulas.size(), '\x01');
            continue;
        }
        if (s.starts_with("$$") || s.starts_with("\\[")) {
            if (s.size() < 5) {
                throw std::runtime_error("empty display");
            }
            auto tex = s.substr(2, s.size() - 4);
            int number = 0;
            if (auto p = equation_command(tex, "label"); p != std::string::npos) {
                const auto [name, end] = equation_argument(tex, p + 6);
                number = ++equationNumber;
                register_label(name, number, b);
                tex.erase(p, end - p + 1);
                if (equation_command(tex, "label") != std::string::npos) {
                    throw std::runtime_error("multiple equation labels");
                }
            }
            append(tex, true, number);
            s = "\x01";
            continue;
        }
        std::string out;
        for (size_t i = 0; i < s.size();) {
            std::string_view tail(s.data() + i, s.size() - i);
            if (tail.starts_with("\\$")) {
                out += '$';
                i += 2;
                continue;
            }
            const auto [delimiter, end] = inline_math_at(s, i);
            if (!delimiter) {
                out += s[i++];
                continue;
            }
            const auto start = i + delimiter;
            append(s.substr(start, end - start), false);
            out += '\x01';
            i = end + delimiter;
        }
        s = std::move(out);
    }
    // Explicit anchors may still be encoded as inline markers at this stage.
    std::set<std::string> occupied;
    if (!labels.empty()) {
        for (const auto& block : doc.blocks) {
            if (!block.component.anchor.empty()) {
                occupied.insert(block.component.anchor);
            }
            const auto& text = block.text;
            for (size_t i = 0; (i = text.find('\x07', i)) != text.npos;) {
                const auto end = text.find('\x08', ++i);
                if (end == text.npos) {
                    throw std::runtime_error("unclosed block anchor");
                }
                occupied.insert(text.substr(i, end - i));
                i = end + 1;
            }
        }
    }
    size_t next = 0;
    for (auto& b : doc.blocks) {
        auto& s = b.text;
        if (b.component.style == NodeStyle::code) {
            continue;
        }
        auto nextRef = equation_command(s, "eqref");
        if (nextRef == s.npos) {
            continue;
        }
        std::string out;
        bool linked = false;
        for (size_t pos = 0; pos < s.size();) {
            if (pos != nextRef) {
                if (s[pos] == '\x04') {
                    linked = true;
                }
                if (s[pos] == '\x06') {
                    linked = false;
                }
                out += s[pos++];
                continue;
            }
            const auto [name, end] = equation_argument(s, pos + 6);
            nextRef = equation_command(s, "eqref", end + 1);
            const auto it = labels.find(name);
            if (it == labels.end()) {
                throw std::runtime_error("undefined equation: " + name);
            }
            const auto& eq = it->second;
            if (!linked) {
                auto& anchor = eq.block->component.anchor;
                if (anchor.empty()) {
                    do {
                        anchor = "eqref:" + std::to_string(++next);
                    } while (!occupied.insert(anchor).second);
                }
                out += '\x04' + anchor + '\x05';
            }
            out += "(" + std::to_string(eq.number) + ")";
            if (!linked) {
                out += '\x06';
            }
            pos = end + 1;
        }
        s = std::move(out);
    }
}
} // namespace typiset
