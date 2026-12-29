#include "core/Engine.h"
#include <algorithm>
#include <cmath>
namespace ts {
void Engine::prepare(double sampleRate, int channels) {
    sr_ = sampleRate;
    channels_ = std::clamp(channels, 1, kMaxChannels);
    voice_.prepare(sampleRate, channels_);
    medium_.prepare(sampleRate);
    key_ = {};
}
void Engine::setPattern(int index, const Pattern& p) {
    if (index < 0 || index > 3) return;
    std::lock_guard<std::mutex> lock(mutex_);
    pending_[(size_t) index] = p;
    dirty_[(size_t) index] = true;
}
void Engine::setRows(int index, const std::array<RowSettings, 2>& rows) {
    if (index >= 0 && index < 4) patterns_[(size_t) index].rows = rows;
}
void Engine::select(int index) { selected_ = std::clamp(index, 0, 3); }

void Engine::process(float* const* io, int numSamples, const Transport& t) {
    if (std::unique_lock<std::mutex> lock { mutex_, std::try_to_lock }; lock.owns_lock())
        for (size_t i = 0; i < 4; ++i)
            if (dirty_[i]) { std::swap(patterns_[i], pending_[i]); dirty_[i] = false; }   // no allocation here

    const int index = selected_;
    const Pattern& p = patterns_[(size_t) index];
    const double bpm = std::max(t.bpm, 1.0), ppqPerSample = bpm / 60.0 / sr_, secondsPerBeat = 60.0 / bpm;
    if (std::fabs(t.ppq - expectedPpq_) > 0.01) key_ = {};   // the host jumped or looped
    expectedPpq_ = t.ppq + numSamples * ppqPerSample;

    for (int n = 0; n < numSamples; ++n) {
        float frame[kMaxChannels] {};
        for (int c = 0; c < channels_; ++c) frame[c] = io[c][n];

        if (!t.playing) {
            voice_.reset();
            key_ = {};
        } else {
            const double ppq = t.ppq + n * ppqPerSample + 1e-7;
            const Block* block = nullptr;
            int row = 0;
            for (; row < 2; ++row)
                if ((block = blockAt(p.blocks[(size_t) row], ppq, p.stepsPerBar, p.bars))) break;
            Key key;
            if (block) key = { index, row, block->startStep, (long long) std::floor(ppq / patternPpq(p.bars)) };
            if (!(key == key_)) {
                key_ = key;
                if (block) {
                    row_ = p.rows[(size_t) row];
                    const double step = stepPpq(p.stepsPerBar);
                    blockOffset_ = std::max(0.0, (wrapPpq(ppq, p.bars) - block->startStep * step) * secondsPerBeat);
                    if (blockOffset_ * sr_ < 1.5) blockOffset_ = 0;
                    samplesInBlock_ = 0;
                    StopSettings s = row_.stop;
                    s.brakeSeconds = row_.lengthBeats * secondsPerBeat;
                    voice_.setSpeedSmoothing(row_.smoothing * 0.03);
                    voice_.start(s, block->lengthSteps * step * secondsPerBeat, 4.0 * secondsPerBeat, blockOffset_);
                    const auto seed = (uint64_t) (key.loop * 1024 + key.step * 2 + row);
                    medium_.startBlock(row_.medium, seed);
                } else {
                    voice_.stop();
                }
            }
            voice_.setWobble(block ? medium_.speedWobble(blockOffset_ + (double) samplesInBlock_++ / sr_) : 1.0);
        }

        voice_.processFrame(frame, [this](float* wet, int channels, double speed) {
            float* ch[kMaxChannels] { &wet[0], &wet[1] };
            medium_.process(ch, channels, 1, speed, row_.smoothing);
        });
        for (int c = 0; c < channels_; ++c) io[c][n] = frame[c];
    }
}
}
