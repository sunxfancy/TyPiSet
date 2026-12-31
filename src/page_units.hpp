#pragma once
#include <typiset/typiset.hpp>
#include <stdexcept>

namespace typiset::page_units {
// Use an otherwise invalid dimension for fractional paper sizes. Old readers
// reject these targets instead of silently printing at the wrong size.
inline constexpr int kMarker = 100000000;

inline int points(int milli) {
    return (milli + 500) / 1000;
}

inline bool valid(int nominal, int milli) {
    return nominal >= 120 && nominal <= 20000 &&
           (!milli || (milli >= 120000 && milli <= 20000000 && points(milli) == nominal));
}

inline int encode(int nominal, int milli) {
    if (!valid(nominal, milli)) {
        throw std::runtime_error("invalid physical page dimension");
    }
    return milli && milli % 1000 ? kMarker + milli : nominal;
}

inline int decode(int wire, int& milli) {
    milli = wire >= kMarker ? wire - kMarker : 0;
    if (wire >= kMarker && (milli < 120000 || milli > 20000000 || milli % 1000 == 0)) {
        throw std::runtime_error("invalid fractional page dimension");
    }
    const auto value = milli ? points(milli) : wire;
    if (!valid(value, milli)) {
        throw std::runtime_error("invalid page dimension");
    }
    return value;
}
} // namespace typiset::page_units
