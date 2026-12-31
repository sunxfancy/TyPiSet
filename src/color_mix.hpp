#pragma once
#include <algorithm>
#include <cmath>

namespace typiset {
inline int mix_rgb(int a, int b, double percent) {
    const double t = std::clamp(percent, 0.0, 100.0) / 100.0;
    auto ch = [&](int shift) {
        const int first_channel = (a >> shift) & 255;
        const int second_channel = (b >> shift) & 255;
        return int(std::lround(first_channel * t + second_channel * (1.0 - t)));
    };
    return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

} // namespace typiset
