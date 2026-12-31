#pragma once
#include <array>
#include <string>
#include <string_view>

namespace typiset::units {
struct Unit {
    std::array<int, 7> dims{};
    double scale = 1;
    std::string tex;
};

Unit parse_unit(std::string_view input);
std::string format_measurement(std::string_view source);

struct Conversion {
    double value = 0, result = 0;
    std::string from_tex, to_tex;
};

Conversion convert(std::string_view line);
} // namespace typiset::units
