#include "Processor.h"
#include "Editor.h"

namespace {
const char* const kNames[8] = { "len", "str", "smo", "mix", "curve", "bend", "ret", "med" };

juce::String lengthText(float knob, int) {
    const double beats = ts::lengthBeatsFromKnob(knob);
    if (beats <= 0) return utf8("cały blok");
    const double parts = 4.0 / beats;
    if (parts <= 1.05) return utf8("1 takt");
    return "1/" + juce::String(parts, std::abs(parts - std::round(parts)) < 0.05 ? 0 : 1);
}

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    using Float = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<Choice>(juce::ParameterID { "pattern", 1 }, "Pattern", juce::StringArray { "1", "2", "3", "4" }, 0));
    for (int p = 0; p < 4; ++p)
        for (int r = 0; r < 2; ++r) {
            const juce::String label = "P" + juce::String(p + 1) + (r == 0 ? " A " : " B ");
            auto id = [&](const char* n) { return juce::ParameterID { paramId(p, r, n), 1 }; };
            auto percent = juce::AudioParameterFloatAttributes().withStringFromValueFunction(
                [](float v, int) { return juce::String(juce::roundToInt(v * 100)) + "%"; });
            auto knob = [&](const char* n, const char* name, float lo, float def) {
                l.add(std::make_unique<Float>(id(n), label + utf8(name), juce::NormalisableRange<float>(lo, 1.0f), def, percent));
            };
            l.add(std::make_unique<Float>(id("len"), label + utf8("Długość"), juce::NormalisableRange<float>(0.0f, 1.0f), 1.0f,
                                          juce::AudioParameterFloatAttributes().withStringFromValueFunction(lengthText)));
            knob("str", "Siła", 0.1f, 1.0f);
            knob("smo", "Wygładzenie", 0.0f, 0.3f);
            knob("mix", "Mix", 0.0f, 1.0f);
            l.add(std::make_unique<Choice>(id("curve"), label + "Krzywa",
                                           juce::StringArray { utf8("równa"), "leniwa", "ostra", utf8("własna") }, 0));
            l.add(std::make_unique<Float>(id("bend"), label + utf8("Wygięcie"), juce::NormalisableRange<float>(-1.0f, 1.0f), 0.0f));
            l.add(std::make_unique<Choice>(id("ret"), label + utf8("Powrót"), juce::StringArray { "skok", utf8("rozpęd") }, 0));
            l.add(std::make_unique<Choice>(id("med"), label + utf8("Nośnik"),
                                           juce::StringArray { utf8("Taśma"), "Kaseta", "Winyl", "Stary winyl" }, 0));
        }
    return l;
}
}

TapeStopProcessor::TapeStopProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "state", layout()) {
    pattern = params.getRawParameterValue("pattern");
    for (int p = 0; p < 4; ++p)
        for (int r = 0; r < 2; ++r)
            for (int i = 0; i < 8; ++i) values[p][r][i] = params.getRawParameterValue(paramId(p, r, kNames[i]));
}

ts::RowSettings TapeStopProcessor::readRow(int p, int r) const {
    auto v = [&](int i) { return values[p][r][i]->load(); };
    ts::RowSettings row;
    row.lengthBeats = ts::lengthBeatsFromKnob(v(0));
    row.stop.strength = v(1);
    row.smoothing = v(2);
    row.stop.mix = v(3);
    row.stop.curve = (ts::CurveType) juce::roundToInt(v(4));
    row.stop.bend = v(5);
    row.stop.ret = (ts::Return) juce::roundToInt(v(6));
    row.medium = (ts::MediumType) juce::roundToInt(v(7));
    return row;
}

bool TapeStopProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto out = l.getMainOutputChannelSet();
    return l.getMainInputChannelSet() == out
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void TapeStopProcessor::prepareToPlay(double sampleRate, int) {
    engine.prepare(sampleRate, getTotalNumInputChannels());
    // Test pattern until the grid editor exists: A on the 2nd quarter, B on the 4th.
    for (int p = 0; p < 4; ++p) {
        ts::Pattern pat;
        pat.blocks[0] = { { 4, 4 } };
        pat.blocks[1] = { { 12, 4 } };
        pat.rows = { readRow(p, 0), readRow(p, 1) };
        engine.setPattern(p, pat);
    }
}

void TapeStopProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    ts::Transport transport { false, 120.0, 0.0 };
    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
            if (auto ppq = position->getPpqPosition())
                transport = { position->getIsPlaying(), position->getBpm().orFallback(120.0), *ppq };

    for (int p = 0; p < 4; ++p) engine.setRows(p, { readRow(p, 0), readRow(p, 1) });
    engine.select(juce::roundToInt(pattern->load()));
    engine.process(buffer.getArrayOfWritePointers(), buffer.getNumSamples(), transport);
}

juce::AudioProcessorEditor* TapeStopProcessor::createEditor() { return new TapeStopEditor(*this); }

void TapeStopProcessor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml = params.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void TapeStopProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(params.state.getType())) params.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TapeStopProcessor(); }
