#include "core/Presets.h"
#include <cassert>
#include <cmath>
#include <cstring>
using namespace ts;
int main() {
    assert(lengthBeatsFromKnob(1.0) == 0.0);                       // whole block
    assert(std::fabs(lengthBeatsFromKnob(0.0) - 0.125) < 1e-9);    // 1/32
    assert(std::fabs(lengthBeatsFromKnob(0.9989) - 4.0) < 0.02);   // 1 bar
    double prev = 0;
    for (int i = 0; i < 999; ++i) { double b = lengthBeatsFromKnob(i / 1000.0); assert(b > prev); prev = b; }
    assert(knobFromLengthBeats(0.0) == 1.0);
    for (double b : { 0.25, 0.7, 2.0, 4.0 }) assert(std::fabs(lengthBeatsFromKnob(knobFromLengthBeats(b)) - b) < 1e-6);

    assert(kFactoryPresets.size() == 8);
    assert(std::strcmp(kFactoryPresets[0].name, "Klasyczny stop") == 0);
    const RowSettings r = applyPreset(kFactoryPresets[3], RowSettings {});   // Leniwa taśma
    assert(r.lengthBeats == 0 && r.stop.curve == CurveType::Lazy && r.stop.ret == Return::SpinUp);
    assert(r.stop.strength == 1.0 && r.smoothing == 0.6);
    RowSettings keep; keep.medium = MediumType::Vinyl; keep.stop.mix = 0.5;
    const RowSettings k = applyPreset(kFactoryPresets[1], keep);
    assert(k.medium == MediumType::Vinyl && k.stop.mix == 0.5 && k.lengthBeats == 0.5);
}
