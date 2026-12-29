#pragma once
#include "Processor.h"

class TapeStopEditor : public juce::AudioProcessorEditor {
public:
    explicit TapeStopEditor(TapeStopProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void attach();                 // bind the controls to the shown pattern and row
    void applyPreset(int index);
    void set(const char* name, float value);

    TapeStopProcessor& processor;
    juce::ComboBox pattern, row, preset, curve, ret, medium;
    juce::Slider knobs[5];
    juce::Label labels[5];
    std::unique_ptr<juce::ParameterAttachment> patternWatch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> knobLinks[5];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> curveLink, retLink, mediumLink;
};
