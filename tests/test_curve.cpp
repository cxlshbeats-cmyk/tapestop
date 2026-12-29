#include "core/Curve.h"
#include <cassert>
#include <cmath>
int main() {
    using namespace ts;
    for (auto c : { CurveType::Even, CurveType::Lazy, CurveType::Sharp, CurveType::Custom }) {
        assert(brakeSpeed(c, 0, 1, 0) == 1.0);
        assert(brakeSpeed(c, 1, 1, 0) == 0.0);
        double prev = 1.0;
        for (int i = 1; i <= 100; ++i) {
            double s = brakeSpeed(c, i / 100.0, 1, 0.5);
            assert(s <= prev); prev = s;
        }
    }
    assert(brakeSpeed(CurveType::Even, 1, 0.5, 0) == 0.5);
    assert(spinSpeed(0, 0) == 0.0);
    assert(spinSpeed(1, 0) == 1.0);
}
