#include <typiset/error.hpp>
#include "color_mix.hpp"
#include "incremental.hpp"
#include "equation_syntax.hpp"
#include "inline_math.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include "compiler_internal.hpp"

namespace typiset {
namespace {

int math_atom(std::string spec) {
    for (char& c : spec) {
        c = char(std::tolower(static_cast<unsigned char>(c)));
    }
    if (spec == "red") {
        return 0xff0000;
    }
    if (spec == "blue") {
        return 0x0000ff;
    }
    if (spec == "green") {
        return 0x008000;
    }
    if (spec == "navyblue") {
        return 0x006eb8;
    }
    if (spec == "black") {
        return 0;
    }
    if (spec == "white") {
        return 0xffffff;
    }
    if (spec == "yellow") {
        return 0xffff00;
    }
    if (spec.starts_with("#") && (spec.size() == 4 || spec.size() == 7)) {
        if (spec.size() == 4) {
            spec = std::string("#") + spec[1] + spec[1] + spec[2] + spec[2] + spec[3] + spec[3];
        }
        return std::stoi(spec.substr(1), nullptr, 16);
    }
    return -1;
}

int math_rgb(std::string spec) {
    while (!spec.empty() && (spec.front() == ' ' || spec.front() == '\t')) {
        spec.erase(spec.begin());
    }
    bool complement = false;
    if (!spec.empty() && spec.front() == '-') {
        complement = true;
        spec.erase(spec.begin());
    }
    int current = math_atom(spec.substr(0, spec.find('!')));
    if (current < 0) {
        current = 0x1a3366;
    }
    if (complement) {
        current = 0xffffff - current;
    }
    size_t bang = spec.find('!');
    while (bang != std::string::npos) {
        const auto next = spec.find('!', bang + 1);
        const auto pct =
            spec.substr(bang + 1, next == std::string::npos ? std::string::npos : next - bang - 1);
        double percent = 100;
        std::string other = "white";
        const auto split = pct.find_first_not_of("0123456789.");
        if (split == std::string::npos) {
            percent = std::stod(pct);
        } else {
            percent = std::stod(pct.substr(0, split));
            other = pct.substr(split);
        }
        if (next != std::string::npos) {
            other = spec.substr(next + 1,
                                spec.find('!', next + 1) == std::string::npos
                                    ? std::string::npos
                                    : spec.find('!', next + 1) - next - 1);
        }
        int rhs = math_atom(other);
        if (rhs < 0) {
            rhs = 0xffffff;
        }
        current = mix_rgb(current, rhs, percent);
        if (next == std::string::npos) {
            break;
        }
        bang = next;
    }
    return current;
}

struct Equation {
    std::string number;
    Block* block;
};

using Labels = std::map<std::string, Equation>;

struct EquationTag {
    std::string text;
    bool starred = false;
    bool left = false;
    bool present = false;
    bool math = false;
};

std::string trim_copy(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == text.npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return std::string(text.substr(first, last - first + 1));
}

EquationTag take_equation_tag(std::string& tex) {
    EquationTag tag;
    if (equation_command(tex, "leqno") != std::string::npos) {
        tag.left = true;
        const auto pos = equation_command(tex, "leqno");
        tex.erase(pos, 6);
    }
    if (equation_command(tex, "reqno") != std::string::npos) {
        tag.left = false;
        const auto pos = equation_command(tex, "reqno");
        tex.erase(pos, 6);
    }
    auto pos = equation_command(tex, "tag*");
    bool starred = pos != std::string::npos;
    if (!starred) {
        pos = equation_command(tex, "tag");
    }
    if (pos == std::string::npos) {
        tex = trim_copy(tex);
        return tag;
    }
    const auto open = tex.find_first_not_of(" \t\r\n", pos + (starred ? 5 : 4));
    if (open == std::string::npos || tex[open] != '{') {
        throw Error(ErrorCode::math, "expected equation tag in braces");
    }
    int depth = 0;
    size_t close = std::string::npos;
    for (size_t i = open; i < tex.size(); ++i) {
        if (tex[i] == '{') {
            ++depth;
        } else if (tex[i] == '}' && --depth == 0) {
            close = i;
            break;
        }
    }
    if (close == std::string::npos) {
        throw Error(ErrorCode::math, "unclosed equation tag");
    }
    tag.text = trim_copy(std::string_view(tex).substr(open + 1, close - open - 1));
    if (tag.text.size() >= 2 && tag.text.front() == '$' && tag.text.back() == '$') {
        tag.text = trim_copy(std::string_view(tag.text).substr(1, tag.text.size() - 2));
        tag.math = true;
    }
    if (tag.text.find('\\') != std::string::npos) {
        tag.math = true;
    }
    if (tag.text.empty() || tag.text.size() > 64 ||
        tag.text.find_first_of("$\x01") != std::string::npos) {
        throw Error(ErrorCode::math, "invalid equation tag");
    }
    tex.erase(pos, close - pos + 1);
    if (equation_command(tex, "tag") != std::string::npos ||
        equation_command(tex, "tag*") != std::string::npos) {
        throw Error(ErrorCode::math, "multiple equation tags");
    }
    tag.starred = starred;
    tag.present = true;
    tex = trim_copy(tex);
    return tag;
}

std::string render_tag(const EquationTag& tag) {
    if (!tag.present) {
        return {};
    }
    if (tag.math) {
        return tag.starred ? tag.text : "(" + tag.text + ")";
    }
    return tag.starred ? "\\mathrm{" + tag.text + "}" : "\\mathrm{(" + tag.text + ")}";
}

std::string apply_tag(std::string tex, const EquationTag& tag) {
    if (!tag.present) {
        return tex;
    }
    const auto mark = render_tag(tag);
    return tag.left ? mark + "\\qquad " + tex : tex + "\\qquad " + mark;
}

} // namespace

void prepare_math(Document& doc,
                  Diagnostics& diagnostics,
                  const CompileCache* previous,
                  CompileCache& current,
                  int budget_mib) {
    if (budget_mib < 1 || budget_mib > 512) {
        throw Error(ErrorCode::argument, "math budget must be between 1 and 512 MiB");
    }
    const auto budget = static_cast<size_t>(budget_mib) * 1024 * 1024;
    Labels labels;
    auto register_label = [&](const std::string& name, std::string number, Block& block) {
        if (!labels.emplace(name, Equation{std::move(number), &block}).second) {
            throw Error(ErrorCode::math, "duplicate equation label: " + name);
        }
    };
    int equation_number = 0;
    auto& cache = current.formulas;
    size_t bytes = 0;
    for (auto& b : doc.blocks) {
        if (b.component.style == NodeStyle::code) {
            continue;
        }
        auto append = [&](const std::string& src, bool display, int number = 0) {
            auto id = std::make_pair(display, src);
            auto found = cache.find(id);
            if (previous && found == cache.end()) {
                auto old = previous->formulas.find(id);
                if (old != previous->formulas.end()) {
                    found = cache.emplace(id, old->second).first;
                    ++current.reused_formulas;
                }
            }
            if (found == cache.end()) {
                auto tex = src;
                std::string colour;
                if (tex.starts_with("\\color{")) {
                    const auto close = tex.find('}');
                    if (close != std::string::npos) {
                        colour = tex.substr(7, close - 7);
                        tex.erase(0, close + 1);
                        if (tex.starts_with("{") && tex.ends_with("}")) {
                            tex = tex.substr(1, tex.size() - 2);
                        }
                    }
                }
                auto formula = render_math(tex, {.display = display}).formula;
                std::string prefix;
                if (!colour.empty()) {
                    const int rgb = math_rgb(colour);
                    std::ostringstream tint;
                    tint.setf(std::ios::fixed);
                    tint.precision(3);
                    tint << ((rgb >> 16) & 255) / 255.0 << ' ' << ((rgb >> 8) & 255) / 255.0 << ' '
                         << (rgb & 255) / 255.0 << " rg ";
                    prefix = tint.str();
                }
                if (!prefix.empty()) {
                    formula.paths = prefix + formula.paths;
                    for (auto& cut : formula.breaks) {
                        cut.offset += int(prefix.size());
                    }
                }
                found = cache.emplace(id, std::move(formula)).first;
            }
            bytes += found->second.paths.size();
            if (bytes > budget) {
                throw Error(ErrorCode::math,
                            "equation data exceeds " + std::to_string(budget_mib) + " MiB");
            }
            b.formulas.push_back(found->second);
            b.formulas.back().number = number;
        };
        auto& s = b.text;
        if (b.component.style == NodeStyle::aligned) {
            auto first = s.find('\t');
            auto second = s.find('\t', first + 1);
            if (first == s.npos || second == s.npos || second + 1 >= s.size()) {
                throw Error(ErrorCode::math, "invalid aligned equation");
            }
            int number = std::stoi(s.substr(0, first));
            equation_number = std::max(equation_number, number);
            if (second > first + 1) {
                append(s.substr(first + 1, second - first - 1), true);
            }
            auto right = s.substr(second + 1);
            const auto tag = take_equation_tag(right);
            if (!b.component.anchor.empty()) {
                register_label(
                    b.component.anchor, tag.present ? tag.text : std::to_string(number), b);
            }
            append(apply_tag(right, tag), true, tag.present ? 0 : number);
            s.assign(b.formulas.size(), '\x01');
            continue;
        }
        if (s.starts_with("$$") || s.starts_with("\\[")) {
            if (s.size() < 5) {
                throw Error(ErrorCode::math, "empty display");
            }
            auto tex = s.substr(2, s.size() - 4);
            const auto tag = take_equation_tag(tex);
            int number = 0;
            if (auto p = equation_command(tex, "label"); p != std::string::npos) {
                const auto [name, end] = equation_argument(tex, p + 6);
                number = ++equation_number;
                register_label(name, tag.present ? tag.text : std::to_string(number), b);
                tex.erase(p, end - p + 1);
                if (equation_command(tex, "label") != std::string::npos) {
                    throw Error(ErrorCode::math, "multiple equation labels");
                }
            }
            // Store a plain numeric tag in the source, outside the rendered
            // paths. Its margin position depends on the export width.
            if (tag.present && !tag.math && !tag.starred && tag.text.size() <= 8 &&
                tag.text.find_first_not_of("0123456789'") == std::string::npos &&
                tag.text.front() != '\'') {
                append(tex, true, 0);
                auto& source = b.formulas.back().tex;
                source += tag.left ? " \\leqno" : "";
                source += " \\tag{" + tag.text + "}";
            } else {
                append(apply_tag(tex, tag), true, tag.present ? 0 : number);
            }
            s = "\x01";
            continue;
        }
        InlineText* parsed = nullptr;
        if (previous) {
            auto [entry, fresh] = current.paragraphs.try_emplace(s);
            parsed = &entry->second;
            if (fresh) {
                auto old = previous->paragraphs.find(s);
                if (old != previous->paragraphs.end()) {
                    *parsed = old->second;
                    fresh = false;
                    ++current.reused_paragraphs;
                }
            }
            if (!fresh) {
                for (const auto& tex : parsed->expressions) {
                    append(tex, false);
                }
                s = parsed->text;
                continue;
            }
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
            auto tex = s.substr(start, end - start);
            append(tex, false);
            if (parsed) {
                parsed->expressions.push_back(std::move(tex));
            }
            out += '\x01';
            i = end + delimiter;
        }
        if (parsed) {
            parsed->text = out;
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
            // Preserve the compact archive for equations with no incoming links.
            for (size_t i = 0; (i = text.find('\x04', i)) != text.npos;) {
                const auto end = text.find('\x05', ++i);
                if (end == text.npos) {
                    throw Error(ErrorCode::math, "unclosed link target");
                }
                if (end - i <= 96) {
                    const auto it = labels.find(text.substr(i, end - i));
                    if (it != labels.end() && it->second.block->component.anchor.empty()) {
                        it->second.block->component.anchor = it->first;
                        occupied.insert(it->first);
                    }
                }
                i = end + 1;
            }
            for (size_t i = 0; (i = text.find('\x07', i)) != text.npos;) {
                const auto end = text.find('\x08', ++i);
                if (end == text.npos) {
                    throw Error(ErrorCode::math, "unclosed block anchor");
                }
                occupied.insert(text.substr(i, end - i));
                i = end + 1;
            }
        }
    }
    size_t next = 0;
    auto next_equation_ref = [&](const std::string& text, size_t from) {
        const size_t eq = equation_command(text, "eqref", from);
        const size_t plain = equation_command(text, "ref", from);
        if (eq == text.npos) {
            return std::pair{plain, false};
        }
        if (plain == text.npos || eq <= plain) {
            return std::pair{eq, true};
        }
        return std::pair{plain, false};
    };
    for (auto& b : doc.blocks) {
        auto& s = b.text;
        if (b.component.style == NodeStyle::code) {
            continue;
        }
        if (next_equation_ref(s, 0).first == s.npos) {
            continue;
        }
        std::string out;
        bool linked = false;
        for (size_t pos = 0; pos < s.size();) {
            const auto [at, eqref] = next_equation_ref(s, pos);
            if (at != pos) {
                if (s[pos] == '\x04') {
                    linked = true;
                }
                if (s[pos] == '\x06') {
                    linked = false;
                }
                out += s[pos++];
                continue;
            }
            const size_t command = eqref ? 6 : 4;
            const auto [name, end] = equation_argument(s, pos + command);
            const auto it = labels.find(name);
            if (it == labels.end()) {
                if (eqref) {
                    diagnostics.add({ErrorCode::math,
                                     "undefined equation: " + name,
                                     {},
                                     Severity::error,
                                     "Add a matching \\label{" + name +
                                         "} to a display equation or correct the reference."});
                }
                out.append(s, pos, end + 1 - pos);
                pos = end + 1;
                continue;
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
            const auto& number = eq.number;
            out += eqref ? "(" + number + ")" : number;
            if (!linked) {
                out += '\x06';
            }
            pos = end + 1;
        }
        s = std::move(out);
    }
}
} // namespace typiset
