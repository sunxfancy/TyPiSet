#include <typiset/error.hpp>
#include <typiset/syntax.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <utility>

namespace typiset::syntax {
Error::Error(std::size_t at, const std::string& message)
    : typiset::Error(ErrorCode::syntax, message, {.byte_offset = at}), offset(at) {}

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
    const std::vector<Rule>& rules_;
    View text_;
    std::size_t cursor_ = 0;
    Token current_{};
    std::vector<Term> result_;
    unsigned count_ = 0;

    void advance() {
        while (cursor_ < text_.size() && View(" \t\r\n\f\v").find(text_[cursor_]) != View::npos) {
            ++cursor_;
        }
        current_ = {text_.substr(cursor_, 0), cursor_};
        if (cursor_ == text_.size()) {
            return;
        }
        if (++count_ > 96) {
            throw Error(cursor_, "Expression too long");
        }
        const auto start = cursor_;
        if (letter(text_[start])) {
            while (cursor_ < text_.size() && (letter(text_[cursor_]) || digit(text_[cursor_]))) {
                ++cursor_;
            }
        } else if (digit(text_[start]) || text_[start] == '.') {
            current_.number = true;
            auto digits = [&] {
                auto begin = cursor_;
                while (cursor_ < text_.size() && digit(text_[cursor_])) {
                    ++cursor_;
                }
                return cursor_ != begin;
            };
            const bool whole = digits();
            if (cursor_ < text_.size() && text_[cursor_] == '.') {
                ++cursor_;
                if (!digits() && !whole) {
                    throw Error(start, "Expected number");
                }
            }
            if (cursor_ < text_.size() && (text_[cursor_] == 'e' || text_[cursor_] == 'E')) {
                ++cursor_;
                if (cursor_ < text_.size() && (text_[cursor_] == '+' || text_[cursor_] == '-')) {
                    ++cursor_;
                }
                if (!digits()) {
                    throw Error(cursor_, "Expected exponent");
                }
            }
        } else {
            std::size_t length = View("(),").find(text_[start]) == View::npos ? 0 : 1;
            for (const auto& rule : rules_) {
                if (rule.symbol.size() > length && text_.substr(start).starts_with(rule.symbol)) {
                    length = rule.symbol.size();
                }
            }
            if (!length) {
                throw Error(start, "Unexpected character");
            }
            cursor_ += length;
        }
        current_.text = text_.substr(start, cursor_ - start);
    }

    void expect(View expected) {
        if (current_.text != expected) {
            throw Error(current_.offset, "Expected " + std::string(expected));
        }
        advance();
    }

    int lookup(bool infix) const {
        for (std::size_t i = 0; i < rules_.size(); ++i) {
            if ((rules_[i].kind == Kind::infix) == infix && current_.text == rules_[i].symbol) {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void primary() {
        if (current_.number) {
            double number = 0;
            const auto begin = current_.text.data();
            auto [ptr, ec] = std::from_chars(begin, begin + current_.text.size(), number);
            if (ec != std::errc{} || ptr != begin + current_.text.size() ||
                !std::isfinite(number)) {
                throw Error(current_.offset, "Expected finite number");
            }
            result_.push_back({-1, number, 0});
            advance();
            return;
        }
        if (current_.text == "(") {
            advance();
            parse(0);
            expect(")");
            return;
        }
        int id = lookup(false);
        if (id < 0) {
            throw Error(current_.offset, "Expected a number, x, or known function");
        }
        const auto& r = rules_[id];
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
            throw Error(current_.offset, "Expected operand");
        }
        result_.push_back({id, 0, arity});
    }

    void parse(int minimum) {
        primary();
        for (;;) {
            const int id = lookup(true);
            if (id < 0 || rules_[id].priority < minimum) {
                return;
            }
            advance();
            parse(rules_[id].priority + (rules_[id].right ? 0 : 1));
            result_.push_back({id, 0, 2});
        }
    }

  public:
    Descent(const std::vector<Rule>& definitions, View source)
        : rules_(definitions), text_(source) {}

    std::vector<Term> run() {
        if (text_.size() > 8192) {
            throw Error(0, "Expression too long");
        }
        advance();
        parse(0);
        if (!current_.text.empty()) {
            throw Error(current_.offset, "Unexpected token " + std::string(current_.text));
        }
        return std::move(result_);
    }
};
} // namespace

int Grammar::add(Rule rule) {
    const bool punctuation =
        rule.kind == Kind::infix || rule.kind == Kind::unary || rule.kind == Kind::surround;
    if (definitions.size() >= 128 || !(punctuation ? symbol(rule.symbol) : word(rule.symbol))) {
        throw typiset::Error(typiset::ErrorCode::argument, "Invalid syntax symbol");
    }
    if ((rule.kind == Kind::infix || rule.kind == Kind::unary || rule.kind == Kind::call) &&
        (rule.priority < 1 || rule.priority > (rule.kind == Kind::call ? 16 : 64))) {
        throw typiset::Error(typiset::ErrorCode::argument, "Invalid precedence or arity");
    }
    if (rule.kind == Kind::prefix) {
        if (rule.pattern.empty() || rule.pattern.size() > 32 ||
            std::ranges::none_of(rule.pattern, [](const auto& s) { return s.empty(); })) {
            throw typiset::Error(typiset::ErrorCode::argument, "Invalid prefix pattern");
        }
        for (const auto& part : rule.pattern) {
            if (!part.empty() && !word(part)) {
                throw typiset::Error(typiset::ErrorCode::argument, "Expected delimiter word");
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
        throw typiset::Error(typiset::ErrorCode::argument,
                             "Duplicate syntax symbol " + rule.symbol);
    }
    definitions.push_back(std::move(rule));
    return static_cast<int>(definitions.size() - 1);
}

std::vector<Term> Grammar::parse(std::string_view input) const {
    return Descent(definitions, input).run();
}
} // namespace typiset::syntax
