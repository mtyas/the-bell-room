#pragma once

#include "Parameters.h"
#include "SampleBank.h"
#include "ModalBellVoice.h"
#include "ChangeRinger.h"
#include "SympatheticBells.h"
#include "NoteTuning.h"
#include "MpeInput.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <bitset>
#include <utility>

namespace BellRoom
{

struct GuiMidiEvent
{
    enum Type : uint8_t
    {
        NoteOn = 0,
        ShakeStrike = 1,
        NoteOff = 2,
        Panic = 3,
        KeyOn = 4, // on the keyboard under the Forge and the Tower: the same as a key of the player's own
        KeyOff = 5
    };
    Type type = NoteOn;
    int bellIndex = 0;
    int midiNote = 72;
    float velocity = 0.8f;
};

struct BellVisualTelemetry
{
    std::atomic<uint32_t> strikeCounter { 0 };
    std::atomic<uint8_t>  held { 0 };
    std::atomic<float>    lastVelocity { 0.0f };
    std::atomic<float>    shakeEnergy { 0.0f };
    std::atomic<int>      lastMidiNote { 72 };
};

struct UITelemetry
{
    std::array<BellVisualTelemetry, 16> bells;
    std::atomic<float> modWheel { 0.0f };
    std::atomic<float> maxPolyAT { 0.0f };
    std::atomic<int>   activeVoices { 0 };
    std::atomic<float> peakL { 0.0f };
    std::atomic<float> peakR { 0.0f };
    std::atomic<uint64_t> ringingRow { 0 }; // 4 bits a bell, 0 when nothing rings
    std::atomic<int>   ringingRowNumber { 0 };
    std::atomic<int>   technique { 0 };
    std::atomic<int>   lastBell { 0 };
    std::atomic<float> bpm { 120.0f };
    std::atomic<bool>  asWritten { false };
};

struct HostClock
{
    double bpm = 120.0;
    bool playing = false;
    bool hasPosition = false;
    double quarterNotes = 0.0;
    double barStart = 0.0;
};

/** Where the bells go: the main stereo pair, then the extra pairs that the host has switched on */
struct BellOutputs
{
    static constexpr int kExtraPairs = 8;
    std::array<float*, kExtraPairs + 1> left {}, right {};
};

class BellRoomSynth
{
public:
    static constexpr int kMaxVoices = 64;
    static constexpr int kFifoCapacity = 128;

    BellRoomSynth();

    void prepare(double newSampleRate) noexcept;
    void reset() noexcept;

    // Called from UI/message thread (lock-free)
    void pushGuiEvent(const GuiMidiEvent& ev) noexcept;

    // Called from audio thread
    void process(const BellOutputs& outputs, int numSamples, const juce::MidiBuffer& midiMessages,
                 const SampleBank& bank, const ParamSnapshot& params, const HostClock& clock) noexcept;
    /** The samples are about to be replaced */
    void dropSamples() noexcept { for (auto& v : voices) v.dropSamples(); }
    /** True once after a panic */
    bool takePanic() noexcept { return std::exchange(panicked, false); }

    static float computeNoteFrequencyHz(int midiNote, int baseOctave, int tuningMode) noexcept;
    static int mapMidiNoteToBellIndex(int midiNote, int bellCount) noexcept;

    UITelemetry telemetry;

    // Settings of this copy of the plugin that aren't part of the sound
    std::atomic<bool> mpeEnabled { false };
    std::atomic<float> mpeBendRange { 48.0f }, bendRange { 2.0f };
    NoteTuning tuning;
    /** The strokes of the last block */
    StrokeLog& getStrokes() noexcept { return strokes; }
    /** The notes that come in hold every stroke already */
    bool playsAsWritten() const noexcept { return asWritten; }
    const ChangeRinger& getRinger() const noexcept { return ringer; }

    // Test helper accessors
    int getActiveVoiceCount() const noexcept;
    int getVoiceStrikeCountForNote(int midiNote) const noexcept;

private:
    void handleMidiMessage(const juce::MidiMessage& msg, const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void handleGuiEvent(const GuiMidiEvent& ev, const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void startBellNote(int midiNote, float velocity, int bellIdx, int channel,
                       const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void pressKey(int midiNote, float velocity, int channel, const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void releaseKey(int midiNote, int channel) noexcept;
    void logReleases() noexcept;
    void ringBell(const ChangeRinger::Blow& blow, const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void showStrike(int bellIdx, int midiNote, float velocity) noexcept;
    void updateBend(ModalBellVoice& v) noexcept;
    float getNoteFrequency(int midiNote, const ParamSnapshot& params) const noexcept;
    bool keysRingMethod(const ParamSnapshot& params) const noexcept { return params.ringMethod > 0 && params.ringStart == 1; }
    int getLowestHeldKey() const noexcept;
    void triggerManualShake(int bellIdx, int midiNote, float velocity,
                            const SampleBank& bank, const ParamSnapshot& params) noexcept;
    void stopBellNote(int midiNote, int channel) noexcept;
    void allNotesOff(bool immediate) noexcept;
    ModalBellVoice* allocateVoice(int midiNote, const ParamSnapshot& params) noexcept;

    double sampleRate = 48000.0;
    std::vector<ModalBellVoice> voices;
    uint64_t ageCounter = 1;
    float smoothPolyGain = 1.0f;

    float modWheel = 0.0f;
    float channelAT = 0.0f;
    bool sustainPedal = false;
    float pitchBendSemis = 0.0f;
    std::array<float, 128> polyAftertouchMap {};

    ChangeRinger ringer;
    SympatheticBells answering;
    MpeInput mpe;
    std::bitset<128> heldKeys;     // keys that ring the method instead of a bell
    int ringingTenor = 60;
    int technique = 0, lastTechniqueParam = 0;
    bool panicked = false;

    StrokeLog strokes;
    int eventAt = 0; // where in the block the event being handled falls
    bool asWritten = false, wasPlaying = false;

    juce::AbstractFifo guiFifo { kFifoCapacity };
    std::array<GuiMidiEvent, kFifoCapacity> guiEventBuffer {};
};

} // namespace BellRoom
