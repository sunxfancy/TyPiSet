#pragma once
#include <typiset/error.hpp>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace typiset::syntax {
struct Error : typiset::Error {
    std::size_t offset;
    Error(std::size_t at, const std::string& message);
};

// Rule indices map to caller-owned semantic actions. Prefix patterns use
// empty strings for expression slots and literal words for delimiters.
enum class Kind { infix, unary, call, surround, prefix, atom };

struct Rule {
    Kind kind;
    std::string symbol;
    int priority = 0;
    bool right = false;
    std::vector<std::string> pattern;
};

struct Term {
    int rule; // -1 for numeric literals
    double number;
    unsigned arity;
};

class Grammar {
    std::vector<Rule> definitions;

  public:
    int add(Rule rule);
    std::vector<Term> parse(std::string_view input) const;
};
} // namespace typiset::syntax
