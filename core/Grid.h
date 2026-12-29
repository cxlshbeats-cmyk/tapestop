#pragma once
#include <cmath>
#include <vector>
namespace ts {
struct Block { int startStep; int lengthSteps; };
inline double stepPpq(int stepsPerBar) { return 4.0 / stepsPerBar; }
inline double patternPpq(int bars) { return 4.0 * bars; }
// Position of ppq inside the looping pattern, also correct for negative ppq.
inline double wrapPpq(double ppq, int bars) {
    const double len = patternPpq(bars);
    const double p = std::fmod(ppq, len);
    return p < 0 ? p + len : p;
}
inline const Block* blockAt(const std::vector<Block>& blocks, double ppq, int stepsPerBar, int bars) {
    const double pos = wrapPpq(ppq, bars), step = stepPpq(stepsPerBar);
    for (const auto& b : blocks)
        if (pos >= b.startStep * step && pos < (b.startStep + b.lengthSteps) * step)
            return &b;
    return nullptr;
}
}
