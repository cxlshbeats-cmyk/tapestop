#pragma once
#include <algorithm>
#include <cmath>
namespace ts {
enum class CurveType { Even, Lazy, Sharp, Custom };
inline double brakeSpeed(CurveType type, double x, double strength, double bend) {
    x = std::clamp(x, 0.0, 1.0);
    double c = x;
    if (type == CurveType::Lazy)   c = x * x * x;
    if (type == CurveType::Sharp)  c = 1.0 - (1.0 - x) * (1.0 - x) * (1.0 - x);
    if (type == CurveType::Custom) c = std::pow(x, std::pow(2.0, 2.0 * bend));
    return 1.0 - strength * c;
}
inline double spinSpeed(double x, double fromSpeed) {
    x = std::clamp(x, 0.0, 1.0);
    return fromSpeed + (1.0 - fromSpeed) * x * x;
}
}
