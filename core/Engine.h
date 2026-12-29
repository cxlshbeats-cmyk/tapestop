#pragma once
#include "core/Grid.h"
#include "core/Medium.h"
#include "core/TapeVoice.h"
#include <array>
#include <atomic>
#include <mutex>
namespace ts {
struct RowSettings {
    StopSettings stop;
    MediumType medium = MediumType::Tape;
    double smoothing = 0.3;
    double lengthBeats = 0;   // brake time in quarter notes, 0 = the whole block
};
struct Pattern {
    int bars = 1, stepsPerBar = 16;
    std::array<std::vector<Block>, 2> blocks;
    std::array<RowSettings, 2> rows;
};
struct Transport { bool playing; double bpm; double ppq; };

class Engine {
public:
    void prepare(double sampleRate, int channels);
    void setPattern(int index, const Pattern&);   // any thread but the audio one
    void setRows(int index, const std::array<RowSettings, 2>&);   // audio thread, no allocation
    void select(int index);
    void process(float* const* io, int numSamples, const Transport&);
private:
    struct Key {
        int pattern = -1, row = -1, step = 0; long long loop = 0;
        bool operator==(const Key& o) const { return pattern == o.pattern && row == o.row && step == o.step && loop == o.loop; }
    };
    std::array<Pattern, 4> patterns_, pending_;
    std::array<bool, 4> dirty_ {};
    std::mutex mutex_;
    std::atomic<int> selected_ { 0 };
    TapeVoice voice_;
    Medium medium_;
    Key key_;
    RowSettings row_;
    double sr_ = 48000, expectedPpq_ = 0, blockOffset_ = 0;
    long long samplesInBlock_ = 0;
    int channels_ = 1;
};
}
