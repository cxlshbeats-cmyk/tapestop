#include "Editor.h"

static const char* const kKnobIds[5] = { "len", "str", "smo", "mix", "bend" };
static const char* const kKnobNames[5] = { "Długość", "Siła", "Wygładzenie", "Mix", "Wygięcie" };

TapeStopEditor::TapeStopEditor(TapeStopProcessor& p) : AudioProcessorEditor(p), processor(p) {
    for (int i = 1; i <= 4; ++i) pattern.addItem("Pattern " + juce::String(i), i);
    row.addItem("Tape Stop A (2. " + utf8("ćwierćnuta") + ")", 1);
    row.addItem("Tape Stop B (4. " + utf8("ćwierćnuta") + ")", 2);
    row.setSelectedId(1, juce::dontSendNotification);
    for (int i = 0; i < (int) ts::kFactoryPresets.size(); ++i) preset.addItem(utf8(ts::kFactoryPresets[(size_t) i].name), i + 1);
    preset.setTextWhenNothingSelected("Preset...");

    auto fill = [this](juce::ComboBox& box, const char* name) {
        auto* choice = dynamic_cast<juce::AudioParameterChoice*>(processor.params.getParameter(paramId(0, 0, name)));
        box.addItemList(choice->choices, 1);
    };
    fill(curve, "curve");
    fill(ret, "ret");
    fill(medium, "med");

    for (auto* box : { &pattern, &row, &preset, &curve, &ret, &medium }) addAndMakeVisible(box);
    for (int i = 0; i < 5; ++i) {
        knobs[i].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knobs[i].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 20);
        labels[i].setText(utf8(kKnobNames[i]), juce::dontSendNotification);
        labels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(knobs[i]);
        addAndMakeVisible(labels[i]);
    }

    // Follows the pattern parameter, so automation in FL also switches the shown knobs.
    patternWatch = std::make_unique<juce::ParameterAttachment>(*processor.params.getParameter("pattern"), [this](float v) {
        pattern.setSelectedId(juce::roundToInt(v) + 1, juce::dontSendNotification);
        attach();
    });
    pattern.onChange = [this] { patternWatch->setValueAsCompleteGesture((float) (pattern.getSelectedId() - 1)); };
    row.onChange = [this] { attach(); };
    preset.onChange = [this] { if (preset.getSelectedId() > 0) applyPreset(preset.getSelectedId() - 1); };

    setSize(560, 270);
    patternWatch->sendInitialUpdate();
}

void TapeStopEditor::attach() {
    const int p = juce::jmax(0, pattern.getSelectedId() - 1), r = row.getSelectedId() - 1;
    for (int i = 0; i < 5; ++i) {
        knobLinks[i].reset();
        knobLinks[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.params, paramId(p, r, kKnobIds[i]), knobs[i]);
    }
    auto link = [&](auto& attachment, const char* name, juce::ComboBox& box) {
        attachment.reset();
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.params, paramId(p, r, name), box);
    };
    link(curveLink, "curve", curve);
    link(retLink, "ret", ret);
    link(mediumLink, "med", medium);
    preset.setSelectedId(0, juce::dontSendNotification);
}

void TapeStopEditor::set(const char* name, float value) {
    auto* parameter = processor.params.getParameter(paramId(pattern.getSelectedId() - 1, row.getSelectedId() - 1, name));
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    parameter->endChangeGesture();
}

void TapeStopEditor::applyPreset(int index) {
    const auto& p = ts::kFactoryPresets[(size_t) index];
    set("len", (float) ts::knobFromLengthBeats(p.lengthBeats));
    set("str", (float) p.strength);
    set("smo", (float) p.smoothing);
    set("curve", (float) (int) p.curve);
    set("ret", (float) (int) p.ret);
    set("bend", 0.0f);
}

void TapeStopEditor::paint(juce::Graphics& g) { g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId)); }

void TapeStopEditor::resized() {
    auto area = getLocalBounds().reduced(12);
    auto top = area.removeFromTop(28);
    pattern.setBounds(top.removeFromLeft(120));
    row.setBounds(top.removeFromLeft(220).reduced(8, 0));
    preset.setBounds(top);
    area.removeFromTop(12);
    auto bottom = area.removeFromBottom(28);
    const int third = bottom.getWidth() / 3;
    curve.setBounds(bottom.removeFromLeft(third).reduced(4, 0));
    ret.setBounds(bottom.removeFromLeft(third).reduced(4, 0));
    medium.setBounds(bottom.reduced(4, 0));
    area.removeFromBottom(12);
    const int width = area.getWidth() / 5;
    for (int i = 0; i < 5; ++i) {
        auto cell = area.removeFromLeft(width);
        labels[i].setBounds(cell.removeFromTop(22));
        knobs[i].setBounds(cell);
    }
}
