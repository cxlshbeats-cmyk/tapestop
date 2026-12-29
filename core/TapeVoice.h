#pragma once
#include "core/Curve.h"
#include <cstdint>
#include <vector>
namespace ts {
enum class Return { Jump, SpinUp };
struct StopSettings {
    double brakeSeconds = 0;   // 0 = the whole block
    double strength = 1;
    CurveType curve = CurveType::Even;
    double bend = 0;
    Return ret = Return::Jump;
    double mix = 1;
};
constexpr int kMaxChannels = 2;

class TapeVoice {
public:
    void prepare(double sampleRate, int channels);   // 30 s buffer, the only allocation
    void start(const StopSettings&, double blockSeconds, double barSeconds, double offsetSeconds);
    void stop();                                     // 10 ms fade back to the live signal
    void reset();
    void process(float* const* io, int numSamples);
    // One frame; fx shapes the wet signal only.
    template <class Fx> void processFrame(float* frame, Fx&& fx) {
        float wet[kMaxChannels] {}, old[kMaxChannels] {};
        write(frame);
        if (cur.env <= 0 && tail.env <= 0 && !cur.on) return;
        render(wet, old);
        fx(wet, channels_, cur.speed);
        const double a = cur.env * cur.mix, b = tail.env * tail.mix;
        for (int c = 0; c < channels_; ++c)
            frame[c] = (float) (frame[c] * (1.0 - a - b) + wet[c] * a + old[c] * b);
        advance();
    }
    double speed() const { return cur.speed; }
    void setWobble(double multiplier) { wobble_ = multiplier; }
    void setSpeedSmoothing(double seconds) { smoothSeconds_ = seconds; }
private:
    struct Head { double pos = 0, speed = 1, env = 0, mix = 1; bool on = false; };
    void write(const float* frame);
    void render(float* wet, float* old);
    void advance();
    void read(const Head&, float* out) const;
    double targetSpeed(double t) const;

    std::vector<float> buf_[kMaxChannels];
    int channels_ = 1;
    int64_t size_ = 0, written_ = 0, validFrom_ = 0, sinceStart_ = 0;
    double sr_ = 48000, fadeStep_ = 0, offset_ = 0, block_ = 1, brake_ = 1, spin_ = 0, wobble_ = 1, smoothSeconds_ = 0;
    StopSettings set_;
    Head cur, tail;
};
}
