#pragma once
#include <cstdint>

namespace td::core {

using Scalar = double;

class NumericUtils {
public:
    NumericUtils() = delete;

    static bool isFinite(Scalar value);
    static bool inClosedRange(Scalar value, Scalar lo, Scalar hi);

    static std::int64_t ceilTolerant(Scalar value, Scalar relEps = 1e-9);
    static std::int64_t floorTolerant(Scalar value, Scalar relEps = 1e-9);

    static bool approxEqual(Scalar a, Scalar b, Scalar relEps = 1e-9);
};

}
