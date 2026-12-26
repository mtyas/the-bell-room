#pragma once

#include "Parameters.h"
#include "Presets.h"
#include "PresetLibrary.h"
#include "ABCompare.h"
#include "EditHistory.h"
#include "SampleBank.h"
#include "BellRoomSynth.h"
#include "RoomReverb.h"
#include "SpaceReverb.h"
#include "ShakeSensor.h"
#include "Handoff.h"
#include "StrokeRecorder.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace BellRoom
{

class BellRoomAudioProcessor : public juce::AudioProcessor,
                               private juce::Timer
{
public:
    BellRoomAudioProcessor();
    ~BellRoomAudioProcessor() override { stopTimer(); }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "The Bell Room"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    BellRoomSynth& getSynth() noexcept { return synth; }
    const SampleBank& getSampleBank() const noexcept { return sampleBank; }

    void applyPreset(int index);

    // ---- The preset browser. Message thread
    PresetLibrary& getPresetLibrary() noexcept { return library; }
    /** A factory preset or one of the player's own */
    bool loadPreset(const juce::String& id);
    juce::String getCurrentPresetId() const;
    /** The sound as it is, without what belongs to the stage: the number of bells, the light and the voices */
    PresetLibrary::Sound captureSound() const;
    /** The preset that is shown, without changing the sound */
    void nameCurrentPreset(const juce::String& id);

    void randomizeBellForge();
    void triggerGuiNoteOn(int bellIndex, int midiNote, float velocity);
    void triggerGuiShake(int bellIndex, int midiNote, float velocity);
    void triggerGuiNoteOff(int bellIndex, int midiNote);
    void triggerKey(int midiNote, float velocity); // velocity 0 lets it go
    void triggerPanic();

    // ---- Message thread
    EditHistory& getHistory() noexcept { return history; }
    ABCompare& getABCompare() noexcept { return abCompare; }
    /** Makes a set of bells the instrument: its partials, and the clapper, decay and size that suit it */
    void applyBellSet(int index);

    /** These return a message for the user, empty if all went well */
    juce::String loadUserBells(const juce::Array<juce::File>& files);
    void clearUserBells();
    void setUserBellRoot(int index, double note);
    const UserBellSet& getUserBells() const noexcept { return userBells; }
    juce::String loadUserSpace(const juce::File& file);
    void clearUserSpace();
    juce::String getUserSpaceName() const { return userSpace.has_value() ? userSpace->name : juce::String(); }

    /** MPE, bend range, tuning, phone shaking and low-power 3D */
    juce::var getSettings() const;
    void setSettings(const juce::var& settings);
    int getSensorPort() const noexcept { return sensor.getPort(); }
    /** Goes up when the user's sounds or settings change, so that the window can follow */
    int getChangeCount() const noexcept { return changeCount.load(); }

    /** The window as it was left: saved in the project */
    struct WindowState
    {
        std::atomic<int> width { 1220 }, height { 780 }, page { 0 };
    };
    WindowState windowState;

    /** Everything that is struck, as notes */
    StrokeRecorder& getRecorder() noexcept { return recorder; }

    /** Takes a new choice of space to the reverb. Runs by itself a few times a second */
    void updateSpace();

private:
    void timerCallback() override { updateSpace(); recorder.collect(); }
    void publishUserBells();
    void applyValues(const std::map<juce::String, float>& values);
    void setParamPlainValue(const char* paramID, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    ParamPointers paramPointers;
    SampleBank sampleBank;
    BellRoomSynth synth;
    RoomReverb roomReverb;
    SpaceReverb spaceReverb;
    PresetLibrary library;
    std::atomic<int> currentProgram { 0 };  // a factory preset, or beyond them one of ownIds
    juce::StringArray ownIds;               // every own preset that was loaded since the start: the history counts on their numbers
    juce::CriticalSection ownIdLock;
    EditHistory history { apvts };
    ABCompare abCompare { *this, {} };

    UserBellSet userBells;
    std::optional<UserSound> userSpace;
    Handoff<UserBellSet> userBellHandoff;
    juce::ValueTree savedUserAudio { "UserAudio" };
    juce::CriticalSection savedLock;
    ShakeSensor sensor;
    StrokeRecorder recorder;
    std::atomic<bool> sendsMidi { false };
    bool lowPower3D = false;
    // Off, everything stays in the main pair, even in hosts that switch every output on
    std::atomic<bool> separateOutputs { false };
    std::atomic<int> changeCount { 0 };
    juce::Random uiRandom;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BellRoomAudioProcessor)
};

} // namespace BellRoom
