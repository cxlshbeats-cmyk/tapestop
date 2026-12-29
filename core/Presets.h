#pragma once
#include "core/Engine.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace ts {
// Length knob 0..1: smooth from 1/32 to one bar; the far right means "whole block" (0 beats).
constexpr double kKnobTop = 0.999;
inline double lengthBeatsFromKnob(double knob) {
    if (knob >= kKnobTop) return 0.0;
    return 0.125 * std::pow(32.0, std::max(knob, 0.0) / kKnobTop);
}
inline double knobFromLengthBeats(double beats) {
    if (beats <= 0) return 1.0;
    const double knob = std::log(beats / 0.125) / std::log(32.0) * kKnobTop;
    return std::clamp(knob, 0.0, std::nextafter(kKnobTop, 0.0));
}
struct Preset { const char* name; double lengthBeats, strength, smoothing; CurveType curve; Return ret; };
inline constexpr std::array<Preset, 8> kFactoryPresets {{
    { "Klasyczny stop",     0,    1.0,  0.3,  CurveType::Even,  Return::Jump },
    { "Szybkie cięcie",     0.5,  1.0,  0.1,  CurveType::Sharp, Return::Jump },
    { "Zająknięcie",        0.25, 1.0,  0.15, CurveType::Sharp, Return::Jump },
    { "Leniwa taśma",       0,    1.0,  0.6,  CurveType::Lazy,  Return::SpinUp },
    { "Ugięcie tonu",       1.0,  0.35, 0.5,  CurveType::Even,  Return::SpinUp },
    { "Koniec frazy",       2.0,  1.0,  0.4,  CurveType::Lazy,  Return::Jump },
    { "Rozpęd po stopie",   0,    1.0,  0.35, CurveType::Even,  Return::SpinUp },
    { "Miękkie zwolnienie", 0,    0.7,  0.9,  CurveType::Even,  Return::Jump },
}};
// A preset shapes the stop; the medium and mix stay as they were.
inline RowSettings applyPreset(const Preset& p, RowSettings row) {
    row.lengthBeats = p.lengthBeats;
    row.smoothing = p.smoothing;
    row.stop.strength = p.strength;
    row.stop.curve = p.curve;
    row.stop.ret = p.ret;
    row.stop.bend = 0;
    return row;
}
}
