#include "core/Medium.h"
#include <algorithm>
#include <cmath>
namespace ts {
static constexpr double kTau = 6.283185307179586;

double Medium::random() {
    state_ ^= state_ << 13; state_ ^= state_ >> 7; state_ ^= state_ << 17;
    return (double) (state_ >> 11) / 9007199254740992.0;
}
void Medium::startBlock(MediumType type, uint64_t seed) {
    type_ = type;
    state_ = seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull;
    if (state_ == 0) state_ = 1;
    for (int i = 0; i < 8; ++i) random();
    phase_ = random() * kTau;
    crackle_ = 0;
    for (int c = 0; c < 2; ++c) low_[c] = high_[c] = smooth_[c] = 0;
}
double Medium::speedWobble(double t) const {
    switch (type_) {
        case MediumType::Tape:     return 1.0;
        case MediumType::Cassette: return 1.0 + 0.004 * std::sin(kTau * 6.0 * t + phase_) + 0.003 * std::sin(kTau * 0.7 * t);
        case MediumType::Vinyl:    return 1.0 + 0.002 * std::sin(kTau * 0.55 * t + phase_);
        case MediumType::OldVinyl: return 1.0 + 0.012 * std::sin(kTau * 0.55 * t + phase_) + 0.006 * std::sin(kTau * 3.1 * t);
    }
    return 1.0;
}
static float coefficient(double hz, double sr) { return (float) (1.0 - std::exp(-kTau * hz / sr)); }

void Medium::process(float* const* io, int channels, int numSamples, double speed, double smoothing) {
    const double s = std::clamp(speed, 0.0, 1.0);
    const float noiseGain = (float) std::sqrt(s);   // surface noise dies with the platter
    const double cutoff = std::max(500.0, 20000.0 * std::pow(s, 2.0 * smoothing));
    const float smoothK = coefficient(cutoff, sr_);
    double hiss = 0, clicksPerSecond = 0, clickAmp = 0, lowHz = 0, highHz = 0;
    if (type_ == MediumType::Cassette) { hiss = 0.003; lowHz = 9000; }
    if (type_ == MediumType::Vinyl)    { hiss = 0.0008; clicksPerSecond = 8; clickAmp = 0.06; }
    if (type_ == MediumType::OldVinyl) { hiss = 0.003; clicksPerSecond = 30; clickAmp = 0.18; lowHz = 4500; highHz = 200; }

    for (int n = 0; n < numSamples; ++n) {
        if (clicksPerSecond > 0 && random() < clicksPerSecond / sr_) crackle_ = (float) ((random() * 2 - 1) * clickAmp);
        for (int c = 0; c < channels && c < 2; ++c) {
            float x = io[c][n];
            if (type_ == MediumType::Tape) x = std::tanh(1.2f * x) / 1.2f;
            if (lowHz > 0)  { low_[c] += coefficient(lowHz, sr_) * (x - low_[c]); x = low_[c]; }
            if (highHz > 0) { high_[c] += coefficient(highHz, sr_) * (x - high_[c]); x -= high_[c]; }
            if (cutoff < 19999.0) { smooth_[c] += smoothK * (x - smooth_[c]); x = smooth_[c]; }
            else smooth_[c] = x;
            if (hiss > 0) x += (float) ((random() * 2 - 1) * hiss) * noiseGain;
            io[c][n] = x + crackle_ * noiseGain;
        }
        crackle_ *= 0.85f;
    }
}
}
