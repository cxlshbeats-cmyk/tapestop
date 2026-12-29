#include "core/TapeVoice.h"
#include "util.h"
#include <cassert>
#include <algorithm>
using namespace ts;

static void run(TapeVoice& v, std::vector<float>& x, size_t from, size_t to, int block = 64) {
    for (size_t i = from; i < to; i += (size_t) block) {
        float* ch[1] = { x.data() + i };
        v.process(ch, (int) std::min((size_t) block, to - i));
    }
}
// 0.5 s of dry signal, then a stop block of 1 s, then release.
static std::vector<float> render(StopSettings s, double sr = 48000, int block = 64, double offset = 0) {
    TapeVoice v; v.prepare(sr, 1);
    auto x = sine(sr, 2.0);
    const size_t a = (size_t) (0.5 * sr), b = (size_t) (1.5 * sr);
    run(v, x, 0, a, block);
    v.start(s, 1.0, 2.0, offset);
    run(v, x, a, b, block);
    v.stop();
    run(v, x, b, x.size(), block);
    return x;
}
static size_t silenceStart(const std::vector<float>& x, double sr) {
    for (size_t i = (size_t) (0.5 * sr); i < x.size(); ++i) {
        bool quiet = true;
        for (size_t k = i; k < i + 200 && quiet; ++k) quiet = std::fabs(x[k]) < 1e-4f;
        if (quiet) return i;
    }
    return 0;
}
int main() {
    const auto dry = sine(48000, 2.0);
    { TapeVoice v; v.prepare(48000, 1); auto x = dry; run(v, x, 0, x.size()); assert(x == dry); }

    StopSettings s { 0.25, 1.0, CurveType::Even, 0.0, Return::Jump, 1.0 };
    auto out = render(s);
    for (size_t i = 24000 + 12500; i < 72000; ++i) assert(std::fabs(out[i]) < 1e-4f);
    assert(maxStep(out) < 0.1f);
    assert(out[90000] == dry[90000]);
    assert(render(s, 48000, 32) == render(s, 48000, 1024));
    for (double sr : { 44100.0, 96000.0 })
        assert(std::fabs(silenceStart(render(s, sr), sr) / sr - silenceStart(out, 48000) / 48000.0) < 0.001);

    auto spin = s; spin.brakeSeconds = 0; spin.ret = Return::SpinUp;
    auto sp = render(spin);
    assert(maxStep(sp) < 0.1f);
    { TapeVoice v; v.prepare(48000, 1); auto x = dry; v.start(spin, 1.0, 2.0, 0); run(v, x, 0, 48000);
      assert(std::fabs(v.speed() - 1.0) < 0.01); }

    assert(maxStep(render(s, 48000, 64, 0.2)) < 0.1f);

    { TapeVoice v; v.prepare(48000, 1); auto x = dry; run(v, x, 0, 24000); v.reset();
      std::vector<float> zero(48000, 0.f); v.start(s, 1.0, 2.0, 0.2); run(v, zero, 0, zero.size());
      for (float f : zero) assert(f == 0.f); }

    { TapeVoice v; v.prepare(8000, 1); auto x = sine(8000, 100.0); StopSettings l = s; l.brakeSeconds = 0;
      v.start(l, 96.0, 2.0, 0); run(v, x, 0, x.size());
      for (float f : x) assert(std::isfinite(f) && std::fabs(f) <= 0.6f); }
}
