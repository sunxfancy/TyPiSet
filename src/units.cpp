#include <typiset/error.hpp>
#include "units.hpp"
#include "numeric.hpp"
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace typiset::units {
namespace {
[[noreturn]] void fail(const std::string& message) {
    throw Error(ErrorCode::script, message);
}

bool digit(char c) {
    return c >= '0' && c <= '9';
}

bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

std::string trim(std::string_view text) {
    size_t start = 0;
    size_t end = text.size();
    while (start < end && (text[start] == ' ' || text[start] == '\t')) {
        ++start;
    }
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) {
        --end;
    }
    return std::string(text.substr(start, end - start));
}

struct Spec {
    double factor;
    std::array<int, 7> powers;
};

const std::unordered_map<std::string, Spec> kCatalog{
    {"m", {1, {1, 0, 0, 0, 0, 0, 0}}},
    {"g", {1e-3, {0, 1, 0, 0, 0, 0, 0}}},
    {"s", {1, {0, 0, 1, 0, 0, 0, 0}}},
    {"A", {1, {0, 0, 0, 1, 0, 0, 0}}},
    {"K", {1, {0, 0, 0, 0, 1, 0, 0}}},
    {"mol", {1, {0, 0, 0, 0, 0, 1, 0}}},
    {"cd", {1, {0, 0, 0, 0, 0, 0, 1}}},
    {"L", {1e-3, {3, 0, 0, 0, 0, 0, 0}}},
    {"min", {60, {0, 0, 1, 0, 0, 0, 0}}},
    {"h", {3600, {0, 0, 1, 0, 0, 0, 0}}},
    {"Hz", {1, {0, 0, -1, 0, 0, 0, 0}}},
    {"N", {1, {1, 1, -2, 0, 0, 0, 0}}},
    {"Pa", {1, {-1, 1, -2, 0, 0, 0, 0}}},
    {"J", {1, {2, 1, -2, 0, 0, 0, 0}}},
    {"W", {1, {2, 1, -3, 0, 0, 0, 0}}},
    {"C", {1, {0, 0, 1, 1, 0, 0, 0}}},
    {"V", {1, {2, 1, -3, -1, 0, 0, 0}}},
};

const std::unordered_map<char, double> kPrefixes{
    {'G', 1e9}, {'M', 1e6}, {'k', 1e3}, {'c', 1e-2}, {'m', 1e-3}, {'u', 1e-6}, {'n', 1e-9}};

std::string collapse_spaces(std::string_view input) {
    std::string text = trim(input);
    std::string out;
    for (size_t i = 0; i < text.size();) {
        if (text[i] == ' ' || text[i] == '\t') {
            while (i < text.size() && (text[i] == ' ' || text[i] == '\t')) {
                ++i;
            }
            if (!out.empty() && (out.back() == '*' || out.back() == '/')) {
                continue;
            }
            if (i < text.size() && (text[i] == '*' || text[i] == '/')) {
                continue;
            }
            out.push_back('*');
            continue;
        }
        out.push_back(text[i++]);
    }
    return out;
}

bool scan_mantissa(std::string_view text, size_t& pos, bool sign) {
    if (sign && pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
        ++pos;
    }
    const size_t start = pos;
    bool digits = false;
    while (pos < text.size() && digit(text[pos])) {
        ++pos;
        digits = true;
    }
    if (pos < text.size() && text[pos] == '.') {
        ++pos;
        while (pos < text.size() && digit(text[pos])) {
            ++pos;
            digits = true;
        }
        if (!digits && pos == start + (sign ? 0 : 0) + 1 && start == pos - 1) {
            // handled below
        }
    }
    if (!digits) {
        return false;
    }
    // Reject a trailing '.' with no surrounding digits already covered: "1." is allowed by JS.
    if (pos == start) {
        return false;
    }
    return true;
}

std::string take_number(std::string_view text, size_t& pos, bool sign, const char* what) {
    const size_t start = pos;
    if (!scan_mantissa(text, pos, sign)) {
        fail(what);
    }
    return std::string(text.substr(start, pos - start));
}
} // namespace

Unit parse_unit(std::string_view input) {
    if (input.size() > 120) {
        fail("Unit expression too long");
    }
    const std::string collapsed = collapse_spaces(input);
    Unit unit;
    int sign = 1;
    size_t pos = 0;
    auto take_token = [&]() -> std::string {
        const size_t start = pos;
        while (pos < collapsed.size() && collapsed[pos] != '*' && collapsed[pos] != '/') {
            ++pos;
        }
        return collapsed.substr(start, pos - start);
    };
    while (pos <= collapsed.size()) {
        const std::string token = take_token();
        if (token.empty()) {
            fail("Invalid unit factor " + token);
        }
        size_t at = 0;
        std::string name;
        while (at < token.size() && letter(token[at])) {
            name.push_back(token[at++]);
        }
        int power = 1;
        if (at < token.size() && token[at] == '^') {
            ++at;
        }
        if (at < token.size()) {
            int exp_sign = 1;
            if (token[at] == '-') {
                exp_sign = -1;
                ++at;
            }
            if (at >= token.size() || token[at] < '1' || token[at] > '9' ||
                at + 1 != token.size()) {
                fail("Invalid unit factor " + token);
            }
            power = exp_sign * (token[at] - '0');
        } else if (name.empty()) {
            fail("Invalid unit factor " + token);
        }
        if (name.empty()) {
            fail("Invalid unit factor " + token);
        }
        std::string resolved = name;
        double prefix = 1;
        if (!kCatalog.contains(resolved) && kPrefixes.contains(resolved[0])) {
            prefix = kPrefixes.at(resolved[0]);
            resolved = resolved.substr(1);
            if (resolved == "min" || resolved == "h") {
                fail("Unexpected prefix on " + resolved);
            }
        }
        if (!kCatalog.contains(resolved)) {
            fail("Unknown unit " + name);
        }
        const auto& spec = kCatalog.at(resolved);
        unit.scale *= std::pow(spec.factor * prefix, power * sign);
        for (int i = 0; i < 7; ++i) {
            unit.dims[static_cast<size_t>(i)] += spec.powers[static_cast<size_t>(i)] * power * sign;
        }
        if (prefix == 1e-6) {
            unit.tex += "\\mu\\mathrm{" + resolved + "}";
        } else {
            unit.tex += "\\mathrm{" + name + "}";
        }
        if (power != 1) {
            unit.tex += "^{" + std::to_string(power) + "}";
        }
        if (pos >= collapsed.size()) {
            break;
        }
        const char op = collapsed[pos++];
        sign = op == '/' ? -1 : 1;
        unit.tex += op == '/' ? "/" : "\\,";
        if (pos >= collapsed.size()) {
            fail("Invalid unit factor ");
        }
    }
    if (!std::isfinite(unit.scale) || unit.scale == 0) {
        fail("Unit scale out of range");
    }
    return unit;
}

std::string format_measurement(std::string_view source) {
    if (source.size() > 256) {
        fail("Measurement too long");
    }
    size_t pos = 0;
    const std::string text(source);
    auto skip = [&] {
        while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t')) {
            ++pos;
        }
    };
    const std::string expected = "Expected value, optional uncertainty and unit: " + text;
    const std::string value = take_number(text, pos, true, expected.c_str());
    std::string digits;
    std::string exponent;
    std::string uncertainty;
    std::string error_exponent;
    if (pos < text.size() && text[pos] == '(') {
        ++pos;
        const size_t start = pos;
        while (pos < text.size() && digit(text[pos])) {
            ++pos;
        }
        if (pos == start || pos >= text.size() || text[pos] != ')') {
            fail("Expected value, optional uncertainty and unit: " + text);
        }
        digits = text.substr(start, pos - start);
        ++pos;
    }
    if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
        ++pos;
        exponent = take_number(text, pos, true, "Expected value, optional uncertainty and unit: ");
        // take_number allows decimal points; exponent should be integer. Recheck.
        if (exponent.find('.') != std::string::npos) {
            fail("Expected value, optional uncertainty and unit: " + text);
        }
    }
    skip();
    if (pos + 3 <= text.size() && text.compare(pos, 3, "+/-") == 0) {
        pos += 3;
        skip();
        uncertainty =
            take_number(text, pos, false, "Expected value, optional uncertainty and unit: ");
        if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
            ++pos;
            error_exponent =
                take_number(text, pos, true, "Expected value, optional uncertainty and unit: ");
            if (error_exponent.find('.') != std::string::npos) {
                fail("Expected value, optional uncertainty and unit: " + text);
            }
        }
    }
    skip();
    if (pos >= text.size() || !letter(text[pos])) {
        fail("Expected value, optional uncertainty and unit: " + text);
    }
    const std::string symbol = text.substr(pos);
    if (!digits.empty() && !uncertainty.empty()) {
        fail("Specify only one uncertainty");
    }
    auto power = [](const std::string& exp) {
        if (exp.empty()) {
            return std::string{};
        }
        std::string digits_only = exp;
        if (!digits_only.empty() && (digits_only[0] == '+' || digits_only[0] == '-')) {
            digits_only.erase(digits_only.begin());
        }
        if (exp.size() > 5) {
            fail("Exponent too long");
        }
        return "\\times10^{" + std::to_string(std::stoi(exp)) + "}";
    };
    std::string tex = value;
    if (!digits.empty()) {
        const auto dot = value.find('.');
        const size_t places = dot == std::string::npos ? 0 : value.size() - dot - 1;
        std::string padded = digits;
        while (padded.size() > 1 && padded.front() == '0') {
            padded.erase(padded.begin());
        }
        if (padded.size() < places + 1) {
            padded.insert(padded.begin(), places + 1 - padded.size(), '0');
        }
        const std::string delta = places ? padded.substr(0, padded.size() - places) + "." +
                                               padded.substr(padded.size() - places)
                                         : padded;
        tex += "\\pm " + delta;
        tex = "(" + tex + ")" + power(exponent);
    } else {
        tex += power(exponent);
        if (!uncertainty.empty()) {
            tex = "(" + tex + "\\pm " + uncertainty + power(error_exponent) + ")";
        }
    }
    return tex + "\\," + parse_unit(symbol).tex;
}

Conversion convert(std::string_view line) {
    const std::string text = trim(line);
    size_t pos = 0;
    Conversion out;
    const size_t start = pos;
    if (!scan_mantissa(text, pos, true)) {
        fail("Expected value unit -> unit");
    }
    if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
        ++pos;
        if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
            ++pos;
        }
        const size_t exp = pos;
        while (pos < text.size() && digit(text[pos])) {
            ++pos;
        }
        if (pos == exp) {
            fail("Expected value unit -> unit");
        }
    }
    const std::string number = text.substr(start, pos - start);
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\t')) {
        ++pos;
    }
    const auto arrow = text.find("->", pos);
    if (arrow == std::string::npos) {
        fail("Expected value unit -> unit");
    }
    const auto from = parse_unit(trim(text.substr(pos, arrow - pos)));
    const auto to = parse_unit(trim(text.substr(arrow + 2)));
    if (from.dims != to.dims) {
        fail("Incompatible dimensions: " + text);
    }
    out.value = numeric::parse_number(number);
    out.result = out.value * (from.scale / to.scale);
    if (!std::isfinite(out.result)) {
        fail("Conversion out of range");
    }
    if (out.result == 0) {
        // Match JS: reject underflow when the source mantissa still has a nonzero digit.
        std::string mantissa = number;
        const auto exp = mantissa.find_first_of("eE");
        if (exp != std::string::npos) {
            mantissa.resize(exp);
        }
        if (mantissa.find_first_of("123456789") != std::string::npos) {
            fail("Conversion out of range");
        }
    }
    out.from_tex = from.tex;
    out.to_tex = to.tex;
    return out;
}
} // namespace typiset::units
