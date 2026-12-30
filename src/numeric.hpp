#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace typiset::numeric {
bool is_number(std::string_view text);
double parse_number(std::string_view text);

struct Sample {
    int n = 0;
    double mean = 0, deviation = 0, median = 0, low = 0, high = 0;
};
Sample summarize(std::string_view data);

struct Tick {
    double value = 0;
    int position = 0;
};

struct LinearAxis {
    double step = 1;
    int low = 0, high = 0;
    std::vector<Tick> ticks;
};
LinearAxis linear_axis(const std::vector<double>& values, int start, int end);

struct LogAxis {
    double low = 0, high = 0;
    bool narrow = false;
    std::vector<Tick> ticks;
};
LogAxis log_axis(const std::vector<double>& values, int start, int end);

struct CategoryScale {
    double minimum = 0, maximum = 0, step = 1;
    int low = 0, high = 0;
};
CategoryScale category_scale(const std::vector<double>& values);

std::vector<std::vector<std::string>> expand_spans(
    const std::vector<std::vector<std::string>>& rows);
} // namespace typiset::numeric
