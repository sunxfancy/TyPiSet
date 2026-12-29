#include <typiset/syntax.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <utility>

namespace typiset::syntax {
Error::Error(std::size_t at, const std::string& message)
    : std::runtime_error(message), offset(at) {}

namespace {
using View = std::string_view;

bool digit(char c) {
    return c >= '0' && c <= '9';
}

bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool word(View s) {
    return !s.empty() && s.size() <= 64 && letter(s.front()) &&
           std::ranges::all_of(s, [](char c) { return letter(c) || digit(c); });
}

bool symbol(View s) {
    return !s.empty() && s.size() <= 8 && s.find_first_not_of("+*/%^!~|&<>=?:-") == View::npos;
}

struct Token {
    View text;
    std::size_t offset;
    bool number = false;
};

class Descent {
    const std::vector<Rule>& rules;
    View text;
    std::size_t cursor = 0;
    Token current{};
    std::vector<Term> result;
    unsigned count = 0;

    void advance() {
        while (cursor < text.size() && View(" \t\r\n\f\v").find(text[cursor]) != View::npos) {
            ++cursor;
        }
        current = {text.substr(cursor, 0), cursor};
        if (cursor == text.size()) {
            return;
        }
        if (++count > 96) {
            throw Error(cursor, "Expression too long");
        }
        const auto start = cursor;
        if (letter(text[start])) {
            while (cursor < text.size() && (letter(text[cursor]) || digit(text[cursor]))) {
                ++cursor;
            }
        } else if (digit(text[start]) || text[start] == '.') {
            current.number = true;
            auto digits = [&] {
                auto begin = cursor;
                while (cursor < text.size() && digit(text[cursor])) {
                    ++cursor;
                }
                return cursor != begin;
            };
            const bool whole = digits();
            if (cursor < text.size() && text[cursor] == '.') {
                ++cursor;
                if (!digits() && !whole) {
                    throw Error(start, "Expected number");
                }
            }
            if (cursor < text.size() && (text[cursor] == 'e' || text[cursor] == 'E')) {
                ++cursor;
                if (cursor < text.size() && (text[cursor] == '+' || text[cursor] == '-')) {
                    ++cursor;
                }
                if (!digits()) {
                    throw Error(cursor, "Expected exponent");
                }
            }
        } else {
            std::size_t length = View("(),").find(text[start]) == View::npos ? 0 : 1;
            for (const auto& rule : rules) {
                if (rule.symbol.size() > length && text.substr(start).starts_with(rule.symbol)) {
                    length = rule.symbol.size();
                }
            }
            if (!length) {
                throw Error(start, "Unexpected character");
            }
            cursor += length;
        }
        current.text = text.substr(start, cursor - start);
    }

    void expect(View expected) {
        if (current.text != expected) {
            throw Error(current.offset, "Expected " + std::string(expected));
        }
        advance();
    }

    int lookup(bool infix) const {
        for (std::size_t i = 0; i < rules.size(); ++i) {
            if ((rules[i].kind == Kind::infix) == infix && current.text == rules[i].symbol) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void primary() {
        if (current.number) {
            double number = 0;
            const auto begin = current.text.data();
            auto [ptr, ec] = std::from_chars(begin, begin + current.text.size(), number);
            if (ec != std::errc{} || ptr != begin + current.text.size() || !std::isfinite(number)) {
                throw Error(current.offset, "Expected finite number");
            }
            result.push_back({-1, number, 0});
            advance();
            return;
        }
        if (current.text == "(") {
            advance();
            parse(0);
            expect(")");
            return;
        }
        int id = lookup(false);
        if (id < 0) {
            throw Error(current.offset, "Expected a number, x, or known function");
        }
        const auto& r = rules[id];
        advance();
        unsigned arity = 0;
        switch (r.kind) {
        case Kind::atom:
            break;
        case Kind::unary:
            parse(r.priority);
            arity = 1;
            break;
        case Kind::call:
            expect("(");
            for (int i = 0; i < r.priority; ++i) {
                if (i) {
                    expect(",");
                }
                parse(0);
                ++arity;
            }
            expect(")");
            break;
        case Kind::surround:
            parse(0);
            expect(r.symbol);
            arity = 1;
            break;
        case Kind::prefix:
            for (const auto& part : r.pattern) {
                if (part.empty()) {
                    parse(0);
                    ++arity;
                } else {
                    expect(part);
                }
            }
            break;
        case Kind::infix:
            throw Error(current.offset, "Expected operand");
        }
        result.push_back({id, 0, arity});
    }

    void parse(int minimum) {
        primary();
        for (;;) {
            const int id = lookup(true);
            if (id < 0 || rules[id].priority < minimum) {
                return;
            }
            advance();
            parse(rules[id].priority + (rules[id].right ? 0 : 1));
            result.push_back({id, 0, 2});
        }
    }

  public:
    Descent(const std::vector<Rule>& definitions, View source) : rules(definitions), text(source) {}

    std::vector<Term> run() {
        if (text.size() > 8192) {
            throw Error(0, "Expression too long");
        }
        advance();
        parse(0);
        if (!current.text.empty()) {
            throw Error(current.offset, "Unexpected token " + std::string(current.text));
        }
        return std::move(result);
    }
};
} // namespace

int Grammar::add(Rule rule) {
    const bool punctuation =
        rule.kind == Kind::infix || rule.kind == Kind::unary || rule.kind == Kind::surround;
    if (definitions.size() >= 128 || !(punctuation ? symbol(rule.symbol) : word(rule.symbol))) {
        throw std::invalid_argument("Invalid syntax symbol");
    }
    if ((rule.kind == Kind::infix || rule.kind == Kind::unary || rule.kind == Kind::call) &&
        (rule.priority < 1 || rule.priority > (rule.kind == Kind::call ? 16 : 64))) {
        throw std::invalid_argument("Invalid precedence or arity");
    }
    if (rule.kind == Kind::prefix) {
        if (rule.pattern.empty() || rule.pattern.size() > 32 ||
            std::ranges::none_of(rule.pattern, [](const auto& s) { return s.empty(); })) {
            throw std::invalid_argument("Invalid prefix pattern");
        }
        for (const auto& part : rule.pattern) {
            if (!part.empty() && !word(part)) {
                throw std::invalid_argument("Expected delimiter word");
            }
        }
    }
    for (const auto& other : definitions) {
        if (other.symbol != rule.symbol) {
            continue;
        }
        if ((other.kind == Kind::unary && rule.kind == Kind::infix) ||
            (other.kind == Kind::infix && rule.kind == Kind::unary)) {
            continue;
        }
        throw std::invalid_argument("Duplicate syntax symbol " + rule.symbol);
    }
    definitions.push_back(std::move(rule));
    return static_cast<int>(definitions.size() - 1);
}

std::vector<Term> Grammar::parse(std::string_view input) const {
    return Descent(definitions, input).run();
}
} // namespace typiset::syntax
