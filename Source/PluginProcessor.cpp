#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace BellRoom
{

BellRoomAudioProcessor::BellRoomAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "BellRoomState", createParameterLayout())
{
    paramPointers.bind(apvts);
}

void BellRoomAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    synth.prepare(sampleRate);
    roomReverb.prepare(sampleRate);
}

void BellRoomAudioProcessor::releaseResources()
{
    synth.reset();
    roomReverb.reset();
}

bool BellRoomAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BellRoomAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    double hostBpm = 120.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
        }
    }

    const ParamSnapshot params = paramPointers.read();
    synth.process(buffer, midiMessages, sampleBank, params, hostBpm);

    float* left = buffer.getWritePointer(0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : left;
    roomReverb.processBlock(left, right, numSamples, params);

    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        peakL = std::max(peakL, std::abs(left[i]));
        peakR = std::max(peakR, std::abs(right[i]));
    }
    synth.telemetry.peakL.store(peakL, std::memory_order_relaxed);
    synth.telemetry.peakR.store(peakR, std::memory_order_relaxed);
}

int BellRoomAudioProcessor::getNumPrograms()
{
    return static_cast<int>(getFactoryPresets().size());
}

void BellRoomAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

const juce::String BellRoomAudioProcessor::getProgramName(int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return "Default";
}

void BellRoomAudioProcessor::setParamPlainValue(const char* paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        const float norm = param->convertTo0to1(plainValue);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

void BellRoomAudioProcessor::applyPreset(int index)
{
    const auto& presets = getFactoryPresets();
    if (presets.empty())
        return;

    const int safeIdx = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
    currentProgram.store(safeIdx, std::memory_order_relaxed);

    // Reset non-stage parameters to defaults so extreme settings from a previous preset do not bleed through
    for (auto* p : getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
        {
            const auto& id = ranged->paramID;
            if (id == ParamIDs::bellCount || id == ParamIDs::lighting ||
                id == ParamIDs::voiceLimit || id == ParamIDs::tuningMode ||
                id == ParamIDs::baseOctave)
            {
                continue;
            }
            const float defNorm = ranged->getDefaultValue();
            if (std::abs(ranged->getValue() - defNorm) > 1e-4f)
            {
                ranged->beginChangeGesture();
                ranged->setValueNotifyingHost(defNorm);
                ranged->endChangeGesture();
            }
        }
    }

    const auto& entry = presets[static_cast<size_t>(safeIdx)];
    for (const auto& [paramId, val] : entry.values)
        setParamPlainValue(paramId.c_str(), val);
}

void BellRoomAudioProcessor::randomizeBellForge()
{
    auto rf = [this](float lo, float hi) { return lo + uiRandom.nextFloat() * (hi - lo); };
    auto ri = [this](int lo, int hi) { return lo + uiRandom.nextInt(hi - lo + 1); };

    setParamPlainValue(ParamIDs::sampleBank, static_cast<float>(ri(0, 2)));
    setParamPlainValue(ParamIDs::sampleMix, rf(0.0f, 75.0f));
    setParamPlainValue(ParamIDs::strikeHardness, rf(20.0f, 90.0f));
    setParamPlainValue(ParamIDs::materialPreset, static_cast<float>(ri(0, 8)));
    setParamPlainValue(ParamIDs::inharmonicity, rf(0.75f, 1.38f));
    setParamPlainValue(ParamIDs::tierceTune, rf(-0.9f, 0.9f));
    setParamPlainValue(ParamIDs::humLevel, rf(10.0f, 110.0f));
    setParamPlainValue(ParamIDs::brightness, rf(30.0f, 95.0f));
    setParamPlainValue(ParamIDs::warbleDepth, rf(8.0f, 80.0f));
    setParamPlainValue(ParamIDs::warbleRate, rf(0.8f, 6.5f));
    setParamPlainValue(ParamIDs::modalDecay, rf(1.8f, 9.5f));
    setParamPlainValue(ParamIDs::hfDamp, rf(18.0f, 68.0f));
    setParamPlainValue(ParamIDs::pitchDrop, rf(-28.0f, 14.0f));

    setParamPlainValue(ParamIDs::partial1, rf(10.0f, 110.0f));
    setParamPlainValue(ParamIDs::partial2, rf(75.0f, 120.0f));
    for (size_t i = 2; i < 8; ++i)
        setParamPlainValue(ParamIDs::partialIDs[i], rf(5.0f, 75.0f / static_cast<float>(i)));

    setParamPlainValue(ParamIDs::clapperType, static_cast<float>(ri(0, 5)));
    setParamPlainValue(ParamIDs::clapperLevel, rf(12.0f, 60.0f));
    setParamPlainValue(ParamIDs::attackMs, (uiRandom.nextFloat() < 0.25f) ? rf(15.0f, 160.0f) : rf(0.4f, 6.0f));
    setParamPlainValue(ParamIDs::jingleAmount, rf(0.0f, 55.0f));
    setParamPlainValue(ParamIDs::sympathy, rf(10.0f, 60.0f));

    setParamPlainValue(ParamIDs::filterMode, static_cast<float>(ri(0, 3) == 3 ? 3 : 0));
    setParamPlainValue(ParamIDs::filterCutoff, rf(5500.0f, 19500.0f));
    setParamPlainValue(ParamIDs::saturation, rf(0.0f, 32.0f));
    setParamPlainValue(ParamIDs::stereoWidth, rf(80.0f, 135.0f));
    setParamPlainValue(ParamIDs::reverbMix, rf(24.0f, 60.0f));
    setParamPlainValue(ParamIDs::reverbSize, rf(40.0f, 92.0f));
    setParamPlainValue(ParamIDs::reverbDecay, rf(1.6f, 7.2f));
    setParamPlainValue(ParamIDs::reverbShimmer, (uiRandom.nextFloat() < 0.45f) ? rf(15.0f, 65.0f) : 0.0f);
}

void BellRoomAudioProcessor::triggerGuiNoteOn(int bellIndex, int midiNote, float velocity)
{
    synth.pushGuiEvent({ GuiMidiEvent::NoteOn, bellIndex, midiNote, velocity });
}

void BellRoomAudioProcessor::triggerGuiShake(int bellIndex, int midiNote, float velocity)
{
    synth.pushGuiEvent({ GuiMidiEvent::ShakeStrike, bellIndex, midiNote, velocity });
}

void BellRoomAudioProcessor::triggerGuiNoteOff(int bellIndex, int midiNote)
{
    synth.pushGuiEvent({ GuiMidiEvent::NoteOff, bellIndex, midiNote, 0.0f });
}

void BellRoomAudioProcessor::triggerPanic()
{
    synth.pushGuiEvent({ GuiMidiEvent::Panic, 0, 0, 0.0f });
}

void BellRoomAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("currentProgram", currentProgram.load(std::memory_order_relaxed), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void BellRoomAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("currentProgram"))
            currentProgram.store(static_cast<int>(tree.getProperty("currentProgram")), std::memory_order_relaxed);
        apvts.replaceState(tree);
    }
}

juce::AudioProcessorEditor* BellRoomAudioProcessor::createEditor()
{
    return new BellRoomAudioProcessorEditor(*this);
}

} // namespace BellRoom

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BellRoom::BellRoomAudioProcessor();
}
