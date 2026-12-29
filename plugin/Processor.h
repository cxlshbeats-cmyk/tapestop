#pragma once
#include "core/Engine.h"
#include "core/Presets.h"
#include <juce_audio_processors/juce_audio_processors.h>

inline juce::String utf8(const char* text) { return juce::String::fromUTF8(text); }
// "p1_a_len" = pattern 1, row A, length
inline juce::String paramId(int pattern, int row, const char* name) {
    return "p" + juce::String(pattern + 1) + (row == 0 ? "_a_" : "_b_") + name;
}

class TapeStopProcessor : public juce::AudioProcessor {
public:
    TapeStopProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Tape Stop"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState params;
private:
    ts::RowSettings readRow(int pattern, int row) const;
    ts::Engine engine;
    std::atomic<float>* values[4][2][8] {};
    std::atomic<float>* pattern = nullptr;
};
