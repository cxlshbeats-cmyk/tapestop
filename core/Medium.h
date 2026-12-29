#pragma once
#include <cstdint>
namespace ts {
enum class MediumType { Tape, Cassette, Vinyl, OldVinyl };
class Medium {
public:
    void prepare(double sampleRate) { sr_ = sampleRate; startBlock(MediumType::Tape, 1); }
    void startBlock(MediumType, uint64_t seed);
    double speedWobble(double tSeconds) const;
    void process(float* const* io, int channels, int numSamples, double speed, double smoothing);
private:
    double random();   // 0..1
    MediumType type_ = MediumType::Tape;
    double sr_ = 48000, phase_ = 0;
    uint64_t state_ = 1;
    float low_[2] {}, high_[2] {}, smooth_[2] {}, crackle_ = 0;
};
}
