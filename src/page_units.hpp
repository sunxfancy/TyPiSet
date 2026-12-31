#pragma once
#include <typiset/error.hpp>
#include <typiset/typiset.hpp>
#include <stdexcept>

namespace typiset::page_units {
// Use an otherwise invalid dimension for fractional paper sizes. Old readers
// reject these targets instead of silently printing at the wrong size.
inline constexpr int kMarker = 100000000;

inline constexpr int kMinPoints = 120;
inline constexpr int kMaxPoints = 20000;
inline constexpr int kMillipoints = 1000;
inline constexpr int kContinuousHeight = 1'000'000'000;

inline constexpr bool valid_dimension(int value) {
    return value >= kMinPoints && value <= kMaxPoints;
}

inline constexpr bool valid_continuous(int width, int margin, int size) {
    return valid_dimension(width) && margin >= 0 && margin <= width / 2 && size >= 6 &&
           size <= 48 && width - 2 * margin >= 3 * size;
}

inline int points(int milli) {
    return (milli + kMillipoints / 2) / kMillipoints;
}

inline bool valid(int nominal, int milli) {
    return valid_dimension(nominal) &&
           (!milli || (milli >= kMinPoints * kMillipoints && milli <= kMaxPoints * kMillipoints &&
                       points(milli) == nominal));
}

inline int encode(int nominal, int milli) {
    if (!valid(nominal, milli)) {
        throw Error(ErrorCode::layout, "invalid physical page dimension");
    }
    return milli && milli % kMillipoints ? kMarker + milli : nominal;
}

inline int decode(int wire, int& milli) {
    milli = wire >= kMarker ? wire - kMarker : 0;
    if (wire >= kMarker && (milli < kMinPoints * kMillipoints ||
                            milli > kMaxPoints * kMillipoints || milli % kMillipoints == 0)) {
        throw Error(ErrorCode::layout, "invalid fractional page dimension");
    }
    const auto value = milli ? points(milli) : wire;
    if (!valid(value, milli)) {
        throw Error(ErrorCode::layout, "invalid page dimension");
    }
    return value;
}
} // namespace typiset::page_units
