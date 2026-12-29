#pragma once
#include <cmath>
#include <vector>
constexpr double kPi = 3.14159265358979323846;
inline std::vector<float> sine(double sr, double seconds, double hz = 440, float amp = 0.5f) {
    std::vector<float> v((size_t) std::llround(sr * seconds));
    for (size_t i = 0; i < v.size(); ++i) v[i] = amp * (float) std::sin(2 * kPi * hz * i / sr);
    return v;
}
inline float maxStep(const std::vector<float>& v) {
    float m = 0;
    for (size_t i = 1; i < v.size(); ++i) m = std::fmax(m, std::fabs(v[i] - v[i - 1]));
    return m;
}
