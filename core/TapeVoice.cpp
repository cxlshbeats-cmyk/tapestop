#include "core/TapeVoice.h"
#include <algorithm>
#include <cmath>
namespace ts {
void TapeVoice::prepare(double sampleRate, int channels) {
    sr_ = sampleRate;
    channels_ = std::clamp(channels, 1, kMaxChannels);
    size_ = (int64_t) (30.0 * sampleRate) + 8;
    for (int c = 0; c < channels_; ++c) buf_[c].assign((size_t) size_, 0.f);
    fadeStep_ = 1.0 / (0.010 * sampleRate);
    written_ = 0;
    reset();
}
void TapeVoice::reset() { cur = {}; tail = {}; validFrom_ = written_; wobble_ = 1; }

double TapeVoice::targetSpeed(double t) const {
    const double spinStart = block_ - spin_;
    auto braking = [&](double at) { return brakeSpeed(set_.curve, at / brake_, set_.strength, set_.bend); };
    if (spin_ > 0 && t >= spinStart) return spinSpeed((t - spinStart) / spin_, braking(spinStart));
    return braking(t);
}

void TapeVoice::start(const StopSettings& s, double blockSeconds, double barSeconds, double offsetSeconds) {
    if (cur.env > 0) tail = cur;          // the previous stop fades out under the new one
    set_ = s;
    block_ = std::max(blockSeconds, 0.001);
    spin_ = s.ret == Return::SpinUp ? std::min(block_ / 4.0, barSeconds / 8.0) : 0.0;
    brake_ = s.brakeSeconds > 0 ? s.brakeSeconds : std::max(block_ - spin_, 0.001);
    offset_ = std::max(offsetSeconds, 0.0);
    sinceStart_ = 0;
    // Joining mid-block: fall behind as far as if the block had played from its start.
    double lag = 0;
    const int steps = offset_ > 0 ? 256 : 0;
    for (int i = 0; i < steps; ++i) lag += (1.0 - targetSpeed((i + 0.5) * offset_ / steps)) * offset_ / steps;
    cur = {};
    cur.on = true;
    cur.mix = s.mix;
    cur.pos = (double) written_ - lag * sr_;
    cur.speed = targetSpeed(offset_);
}

void TapeVoice::stop() { cur.on = false; }

void TapeVoice::write(const float* frame) {
    for (int c = 0; c < channels_; ++c) buf_[c][(size_t) (written_ % size_)] = frame[c];
    ++written_;
}

void TapeVoice::read(const Head& h, float* out) const {
    const int64_t newest = written_ - 1;
    const int64_t oldest = std::max(validFrom_, written_ - size_);
    const double pos = std::clamp(h.pos, (double) std::min(oldest, newest), (double) newest);
    const int64_t i = (int64_t) std::floor(pos);
    const float f = (float) (pos - (double) i);
    const float gain = (float) std::min(1.0, h.speed / 0.05);   // a stopped tape is silent
    for (int c = 0; c < channels_; ++c) {
        auto at = [&](int64_t k) { return buf_[c][(size_t) (std::clamp(k, std::min(oldest, newest), newest) % size_)]; };
        const float y0 = at(i - 1), y1 = at(i), y2 = at(i + 1), y3 = at(i + 2);
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3,
                    c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        out[c] = gain * (((c3 * f + c2) * f + c1) * f + y1);
    }
}

void TapeVoice::render(float* wet, float* old) {
    if (cur.on) {
        const double target = targetSpeed(offset_ + (double) sinceStart_ / sr_);
        if (smoothSeconds_ > 0) cur.speed += (target - cur.speed) * (1.0 - std::exp(-1.0 / (smoothSeconds_ * sr_)));
        else cur.speed = target;
        cur.env = std::min(1.0 - tail.env, cur.env + fadeStep_);
        cur.env = std::max(cur.env, 0.0);
    } else {
        cur.env = std::max(0.0, cur.env - fadeStep_);
    }
    read(cur, wet);
    if (tail.env > 0) read(tail, old);
}

void TapeVoice::advance() {
    ++sinceStart_;
    cur.pos = std::min(cur.pos + cur.speed * wobble_, (double) written_);
    tail.pos = std::min(tail.pos + tail.speed, (double) written_);
    tail.env = std::max(0.0, tail.env - fadeStep_);
}

void TapeVoice::process(float* const* io, int numSamples) {
    for (int n = 0; n < numSamples; ++n) {
        float frame[kMaxChannels] {};
        for (int c = 0; c < channels_; ++c) frame[c] = io[c][n];
        processFrame(frame, [](float*, int, double) {});
        for (int c = 0; c < channels_; ++c) io[c][n] = frame[c];
    }
}
}
