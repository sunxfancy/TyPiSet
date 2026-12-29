#include <map>
#include <stdexcept>
#include <string_view>
#include "compiler_internal.hpp"

namespace typiset {
namespace {
using Labels = std::map<std::string, int>;

std::string key(const std::string& s, size_t start, size_t end) {
    if (end == std::string::npos || end <= start ||
        s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.:-",
                            start) < end) {
        throw std::runtime_error("invalid equation label");
    }
    return s.substr(start, end - start);
}
} // namespace

void prepare_math(Document& doc) {
    Labels labels;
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
            if (first == s.npos || second == s.npos || second <= first + 1 ||
                second + 1 >= s.size()) {
                throw std::runtime_error("invalid aligned equation");
            }
            int number = std::stoi(s.substr(0, first));
            append(s.substr(first + 1, second - first - 1), true);
            append(s.substr(second + 1), true, number);
            s = "\x01\x01";
            continue;
        }
        if (s.starts_with("$$") || s.starts_with("\\[")) {
            if (s.size() < 5) {
                throw std::runtime_error("empty display");
            }
            auto tex = s.substr(2, s.size() - 4);
            int number = 0;
            if (auto p = tex.find("\\label{"); p != std::string::npos) {
                auto end = tex.find('}', p + 7);
                auto name = key(tex, p + 7, end);
                number = static_cast<int>(labels.size()) + 1;
                if (!labels.emplace(name, number).second) {
                    throw std::runtime_error("duplicate equation label: " + name);
                }
                tex.erase(p, end - p + 1);
                if (tex.find("\\label{") != std::string::npos) {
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
            bool paren = tail.starts_with("\\(");
            if (!paren && (s[i] != '$' || i + 1 == s.size() || s[i + 1] == ' ')) {
                out += s[i++];
                continue;
            }
            auto start = i + (paren ? 2 : 1);
            auto end = s.find(paren ? "\\)" : "$", start);
            if (end == std::string::npos) {
                if (paren) {
                    throw std::runtime_error("unclosed inline equation");
                }
                out += s[i++];
                continue;
            }
            append(s.substr(start, end - start), false);
            out += '\x01';
            i = end + (paren ? 2 : 1);
        }
        s = std::move(out);
    }
    for (auto& b : doc.blocks) {
        if (b.component.style == NodeStyle::code) {
            continue;
        }
        auto& s = b.text;
        for (size_t pos = 0; (pos = s.find("\\eqref{", pos)) != std::string::npos;) {
            auto end = s.find('}', pos + 7);
            auto name = key(s, pos + 7, end);
            if (!labels.contains(name)) {
                throw std::runtime_error("undefined equation: " + name);
            }
            auto ref = "(" + std::to_string(labels.at(name)) + ")";
            s.replace(pos, end - pos + 1, ref);
            pos += ref.size();
        }
    }
}
} // namespace typiset
