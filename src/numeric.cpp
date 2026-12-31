#include <typiset/error.hpp>
#include "numeric.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace typiset::numeric {
namespace {
[[noreturn]] void fail(const std::string& message) {
    throw Error(ErrorCode::script, message);
}

bool digit(char c) {
    return c >= '0' && c <= '9';
}

size_t take_digits(std::string_view text, size_t pos) {
    const size_t start = pos;
    while (pos < text.size() && digit(text[pos])) {
        ++pos;
    }
    return pos == start ? std::string_view::npos : pos;
}

bool scan_number(std::string_view text) {
    if (text.empty()) {
        return false;
    }
    size_t pos = 0;
    if (text[pos] == '+' || text[pos] == '-') {
        ++pos;
    }
    const size_t integer = take_digits(text, pos);
    bool digits = integer != std::string_view::npos;
    if (digits) {
        pos = integer;
    }
    if (pos < text.size() && text[pos] == '.') {
        ++pos;
        const size_t fraction = take_digits(text, pos);
        if (fraction != std::string_view::npos) {
            pos = fraction;
            digits = true;
        } else if (!digits) {
            return false;
        }
    }
    if (!digits) {
        return false;
    }
    if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
        ++pos;
        if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
            ++pos;
        }
        const size_t exponent = take_digits(text, pos);
        if (exponent == std::string_view::npos) {
            return false;
        }
        pos = exponent;
    }
    return pos == text.size();
}

int js_round(double value) {
    return static_cast<int>(std::floor(value + 0.5));
}

bool safe_integer(double value) {
    return std::isfinite(value) && value == std::trunc(value) &&
           std::fabs(value) <= 9007199254740991.0;
}

double nice_step(double rough) {
    const double unit = std::pow(10.0, std::floor(std::log10(rough)));
    if (unit == 0) {
        fail("Values too small to plot");
    }
    for (double factor : {1.0, 2.0, 2.5, 5.0, 10.0}) {
        if (factor * unit >= rough) {
            return factor * unit;
        }
    }
    return 10.0 * unit;
}

std::vector<std::string> split_observations(std::string_view data) {
    std::vector<std::string> values;
    size_t pos = 0;
    while (pos < data.size()) {
        while (pos < data.size() && (data[pos] == ' ' || data[pos] == '\t' || data[pos] == '\n' ||
                                     data[pos] == '\r' || data[pos] == ',')) {
            ++pos;
        }
        if (pos >= data.size()) {
            break;
        }
        const size_t start = pos;
        while (pos < data.size() && data[pos] != ' ' && data[pos] != '\t' && data[pos] != '\n' &&
               data[pos] != '\r' && data[pos] != ',') {
            ++pos;
        }
        values.emplace_back(data.substr(start, pos - start));
    }
    return values;
}

bool mantissa_underflows(std::string_view text) {
    size_t pos = 0;
    if (!text.empty() && (text[0] == '+' || text[0] == '-')) {
        pos = 1;
    }
    for (; pos < text.size(); ++pos) {
        const char c = text[pos];
        if (c == 'e' || c == 'E') {
            break;
        }
        if (c >= '1' && c <= '9') {
            return true;
        }
    }
    return false;
}
} // namespace

bool is_number(std::string_view text) {
    return scan_number(text);
}

double parse_number(std::string_view text) {
    if (!scan_number(text)) {
        fail("Expected numeric value: " + std::string(text));
    }
    const std::string owned(text);
    char* end = nullptr;
    const double value = std::strtod(owned.c_str(), &end);
    if (!end || *end || !std::isfinite(value)) {
        fail("Expected numeric value: " + std::string(text));
    }
    return value;
}

Sample summarize(std::string_view data) {
    std::string trimmed(data);
    while (!trimmed.empty() && (trimmed.front() == ' ' || trimmed.front() == '\t' ||
                                trimmed.front() == '\n' || trimmed.front() == '\r')) {
        trimmed.erase(trimmed.begin());
    }
    while (!trimmed.empty() && (trimmed.back() == ' ' || trimmed.back() == '\t' ||
                                trimmed.back() == '\n' || trimmed.back() == '\r')) {
        trimmed.pop_back();
    }
    if (trimmed.empty() || trimmed.front() == ',' || trimmed.back() == ',' ||
        trimmed.find(",,") != std::string::npos || trimmed.find(", ,") != std::string::npos) {
        fail("Missing observation");
    }
    const auto tokens = split_observations(trimmed);
    if (tokens.size() < 2 || tokens.size() > 100000) {
        fail("Expected 2 to 100000 observations");
    }
    Sample sample;
    sample.n = static_cast<int>(tokens.size());
    std::vector<double> sorted;
    sorted.reserve(tokens.size());
    double mean = 0;
    double m2 = 0;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (!scan_number(tokens[i])) {
            fail("Invalid observation " + std::to_string(i + 1) + ": " + tokens[i]);
        }
        const double x = parse_number(tokens[i]);
        if (x == 0 && mantissa_underflows(tokens[i])) {
            fail("Observation underflow");
        }
        const double delta = x - mean;
        mean += delta / static_cast<double>(i + 1);
        m2 += delta * (x - mean);
        sorted.push_back(x);
    }
    std::sort(sorted.begin(), sorted.end());
    sample.mean = mean;
    sample.low = sorted.front();
    sample.high = sorted.back();
    const size_t mid = sorted.size() / 2;
    sample.median =
        sorted.size() % 2 ? sorted[mid] : sorted[mid - 1] + (sorted[mid] - sorted[mid - 1]) / 2;
    if (m2 == 0 && sample.low != sample.high) {
        fail("Variance underflow");
    }
    sample.deviation = std::sqrt(m2 / static_cast<double>(sample.n - 1));
    if (!std::isfinite(sample.mean) || !std::isfinite(sample.deviation) ||
        !std::isfinite(sample.median) || !std::isfinite(sample.low) ||
        !std::isfinite(sample.high)) {
        fail("Statistics out of range");
    }
    return sample;
}

LinearAxis linear_axis(const std::vector<double>& values, int start, int end) {
    if (values.empty()) {
        fail("Scatter range requires rescaling");
    }
    double minimum = *std::min_element(values.begin(), values.end());
    double maximum = *std::max_element(values.begin(), values.end());
    if (minimum == maximum) {
        const double padding = std::fabs(minimum) * .1;
        const double radius = padding != 0 ? padding : 1;
        minimum -= radius;
        maximum += radius;
    }
    const double step = nice_step((maximum - minimum) / 4);
    const double low = std::floor(minimum / step);
    const double high = std::ceil(maximum / step);
    if (!safe_integer(low) || !safe_integer(high) || high <= low || high - low > 6) {
        fail("Scatter range requires rescaling");
    }
    LinearAxis axis;
    axis.step = step;
    axis.low = static_cast<int>(low);
    axis.high = static_cast<int>(high);
    for (int i = axis.low; i <= axis.high; ++i) {
        Tick tick;
        tick.value = i * step;
        tick.position = js_round(start + (end - start) * (static_cast<double>(i) - axis.low) /
                                             (axis.high - axis.low));
        axis.ticks.push_back(tick);
    }
    return axis;
}

LogAxis log_axis(const std::vector<double>& values, int start, int end) {
    if (values.empty()) {
        fail("Scatter range requires rescaling");
    }
    for (double value : values) {
        if (!(value > 0)) {
            fail("Logarithmic scatter coordinates must be positive");
        }
    }
    std::vector<double> logs;
    logs.reserve(values.size());
    for (double value : values) {
        logs.push_back(std::log10(value));
    }
    double low = *std::min_element(logs.begin(), logs.end());
    double high = *std::max_element(logs.begin(), logs.end());
    if (low == high) {
        if (*std::min_element(values.begin(), values.end()) !=
            *std::max_element(values.begin(), values.end())) {
            fail("Scatter range requires rescaling");
        }
        low -= 1;
        high += 1;
    }
    const bool narrow = high - low < 1;
    if (!narrow) {
        low = std::floor(low);
        high = std::ceil(high);
    }
    const int count = narrow ? 4 : std::min(5, static_cast<int>(high - low));
    LogAxis axis;
    axis.low = low;
    axis.high = high;
    axis.narrow = narrow;
    for (int i = 0; i <= count; ++i) {
        Tick tick;
        tick.value =
            low + (narrow ? i * (high - low) / count : std::round(i * (high - low) / count));
        tick.position = js_round(start + (end - start) * (tick.value - low) / (high - low));
        axis.ticks.push_back(tick);
    }
    return axis;
}

CategoryScale category_scale(const std::vector<double>& values) {
    if (values.empty()) {
        fail("Expected chart values");
    }
    CategoryScale scale;
    scale.minimum = std::min(0.0, *std::min_element(values.begin(), values.end()));
    scale.maximum = std::max(0.0, *std::max_element(values.begin(), values.end()));
    const double span = scale.maximum - scale.minimum;
    scale.step = nice_step((span != 0 ? span : 1) / 4);
    scale.low = static_cast<int>(std::floor(scale.minimum / scale.step));
    const double top = scale.maximum != 0 ? scale.maximum : (scale.minimum == 0 ? 1 : 0);
    scale.high = static_cast<int>(std::ceil(top / scale.step));
    return scale;
}

std::vector<std::vector<std::string>>
expand_spans(const std::vector<std::vector<std::string>>& rows) {
    auto out = rows;
    for (size_t r = 1; r < out.size(); ++r) {
        const auto prev = out[r - 1];
        for (size_t c = 0; c < out[r].size(); ++c) {
            if (out[r][c] == "^") {
                out[r][c] = prev[c];
            } else if (out[r][c] == ">") {
                out[r][c] = out[r][c - 1];
            }
        }
    }
    return out;
}
} // namespace typiset::numeric
