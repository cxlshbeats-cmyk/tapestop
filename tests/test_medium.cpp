#include "core/Medium.h"
#include "util.h"
#include <cassert>
using namespace ts;
static std::vector<float> render(MediumType t, uint64_t seed, double speed, double smoothing, double hz) {
    Medium m; m.prepare(48000); m.startBlock(t, seed);
    auto x = sine(48000, 1.0, hz, 0.3f);
    float* ch[1] = { x.data() };
    m.process(ch, 1, (int) x.size(), speed, smoothing);
    return x;
}
static double energy(const std::vector<float>& v) { double e = 0; for (float f : v) e += f * f; return e; }
static double wobble(MediumType t) {
    Medium m; m.prepare(48000); m.startBlock(t, 1); double w = 0;
    for (int i = 0; i < 4000; ++i) w = std::fmax(w, std::fabs(m.speedWobble(i / 1000.0) - 1.0));
    return w;
}
int main() {
    assert(render(MediumType::OldVinyl, 7, 1, 0, 440) == render(MediumType::OldVinyl, 7, 1, 0, 440));
    assert(render(MediumType::OldVinyl, 7, 1, 0, 440) != render(MediumType::OldVinyl, 8, 1, 0, 440));
    assert(wobble(MediumType::Tape) == 0.0);
    assert(wobble(MediumType::OldVinyl) > wobble(MediumType::Cassette));
    assert(energy(render(MediumType::Tape, 1, 0.3, 1, 8000)) < energy(render(MediumType::Tape, 1, 0.3, 0, 8000)));
}
