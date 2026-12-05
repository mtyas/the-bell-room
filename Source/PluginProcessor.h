#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "SampleBank.h"
#include "BellRoomSynth.h"
#include "RoomReverb.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace BellRoom
{

class BellRoomAudioProcessor : public juce::AudioProcessor
{
public:
    BellRoomAudioProcessor();
    ~BellRoomAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "The Bell Room"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram.load(std::memory_order_relaxed); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    BellRoomSynth& getSynth() noexcept { return synth; }
    const SampleBank& getSampleBank() const noexcept { return sampleBank; }

    void applyPreset(int index);
    void randomizeBellForge();
    void triggerGuiNoteOn(int bellIndex, int midiNote, float velocity);
    void triggerGuiShake(int bellIndex, int midiNote, float velocity);
    void triggerGuiNoteOff(int bellIndex, int midiNote);
    void triggerPanic();

private:
    void setParamPlainValue(const char* paramID, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    ParamPointers paramPointers;
    SampleBank sampleBank;
    BellRoomSynth synth;
    RoomReverb roomReverb;
    std::atomic<int> currentProgram { 0 };
    juce::Random uiRandom;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BellRoomAudioProcessor)
};

} // namespace BellRoom
