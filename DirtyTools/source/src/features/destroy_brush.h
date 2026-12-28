#pragma once
#include <cmath>
#include <cstddef>

namespace removal {
inline constexpr size_t previewLimit=400;
inline bool validRadius(double radius) {
    return std::isfinite(radius) && radius>=1 && radius<=50;
}
}
