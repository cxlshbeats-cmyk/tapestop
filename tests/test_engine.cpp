#include "core/Engine.h"
#include "util.h"
#include <cassert>
#include <algorithm>
using namespace ts;

static Pattern pat(bool a, bool b, MediumType m = MediumType::Tape) {
    Pattern p;
    for (auto& r : p.rows) { r.medium = m; r.lengthBeats = 0; }
    p.rows[1].stop.strength = 0.5;
    if (a) p.blocks[0] = { {4, 4} };   // ppq 1..2
    if (b) p.blocks[1] = { {4, 4} };
    return p;
}
struct Opt { int buf = 64; int switchAt = -1; bool playing = true; double bpm2 = 120; };
static std::vector<float> render(const Pattern& p, Opt o = {}, const Pattern* second = nullptr) {
    Engine e; e.prepare(48000, 1); e.setPattern(0, p); if (second) e.setPattern(1, *second);
    auto x = sine(48000, 2.0);
    double ppq = 0;
    for (size_t i = 0; i < x.size();) {
        size_t n = std::min((size_t) o.buf, x.size() - i);
        if (o.switchAt >= 0 && i < (size_t) o.switchAt) n = std::min(n, (size_t) o.switchAt - i);
        if (o.switchAt >= 0 && i == (size_t) o.switchAt) e.select(1);
        const double bpm = i < 48000 ? 120 : o.bpm2;
        float* ch[1] = { x.data() + i };
        e.process(ch, (int) n, { o.playing, bpm, ppq });
        ppq += n * bpm / 60.0 / 48000.0;
        i += n;
    }
    return x;
}
static bool close(const std::vector<float>& a, const std::vector<float>& b) {
    for (size_t i = 0; i < a.size(); ++i) if (std::fabs(a[i] - b[i]) > 1e-4f) return false;
    return true;
}
int main() {
    const auto dry = sine(48000, 2.0);
    auto a = render(pat(true, false));
    size_t first = 0; while (first < a.size() && std::fabs(a[first] - dry[first]) < 1e-4f) ++first;
    assert(first >= 24000 && first < 24000 + 2400);
    assert(maxStep(a) < 0.1f);
    assert(render(pat(true, true)) == a);
    assert(!close(render(pat(true, false, MediumType::OldVinyl)), a));
    auto second = pat(false, true);
    assert(maxStep(render(pat(true, false), { 64, 36000, true, 120 }, &second)) < 0.1f);
    assert(render(pat(true, false), { 64, -1, false, 120 }) == dry);
    assert(render(pat(true, false)) == a);
    assert(close(render(pat(true, false), { 1024 }), a));
    for (float f : render(pat(true, false), { 64, -1, true, 40 })) assert(std::isfinite(f) && std::fabs(f) <= 0.6f);
    // Host loop jumps back into the middle of the block.
    { Engine e; e.prepare(48000, 1); e.setPattern(0, pat(true, false)); auto x = sine(48000, 1.0);
      for (size_t i = 0; i < 48000; i += 480) {
          float* ch[1] = { x.data() + i };
          e.process(ch, 480, { true, 120, i < 24000 ? 1.0 + i / 24000.0 : 1.5 + (i - 24000) / 24000.0 });
      }
      assert(maxStep(x) < 0.1f); }
    // Knob changes on the audio thread apply from the next block.
    { Engine e; e.prepare(48000, 1); e.setPattern(0, pat(true, false)); auto x = sine(48000, 2.0);
      float* ch[1] = { x.data() };
      e.process(ch, 64, { true, 120, 0.0 });
      auto rows = pat(true, false).rows; rows[0].stop.mix = 0.0;
      e.setRows(0, rows);
      ch[0] = x.data() + 64;
      e.process(ch, 96000 - 64, { true, 120, 64 / 24000.0 });
      assert(close(x, sine(48000, 2.0))); }
}
