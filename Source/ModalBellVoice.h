#pragma once

#include "BellSets.h"
#include "SampleBank.h"
#include "ShakingEngine.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cstdint>

namespace BellRoom
{

class ModalBellVoice
{
public:
    static constexpr int kNumPartials = 12;
    static constexpr int kNumShimmerModes = 3;
    static constexpr int kDopplerDelaySize = 512;

    /** The bells of the Forge ("Material Geometry"): how high and how loud each partial is */
    struct MaterialSpec
    {
        std::array<float, kNumPartials> ratios;
        std::array<float, kNumPartials> baseAmps;
    };
    static constexpr int kNumMaterials = 10;
    static const MaterialSpec& getMaterialSpec(int index) noexcept;

    void prepare(double newSampleRate) noexcept;
    void reset() noexcept;

    void startNote(int midiNoteNumber, float targetFrequencyHz, float velocity,
                   int visualBellIdx, uint64_t ageCounter,
                   const SampleBank& bank, const ParamSnapshot& params,
                   Technique howToPlay = Technique::Ring, bool rungByMethod = false) noexcept;

    void triggerStrike(float velocity, const SampleBank& bank, const ParamSnapshot& params, bool isInitial) noexcept;

    void stopNote(bool sustainPedalDown) noexcept;
    void setSustain(bool down) noexcept;
    void setPolyAftertouch(float pressure) noexcept { shaker.setPolyAftertouch(pressure); }
    void setChannelAftertouch(float pressure) noexcept { shaker.setChannelAftertouch(pressure); }
    void setModWheel(float value) noexcept { shaker.setModWheel(value); }
    void setPitchBendSemitones(float semitones) noexcept { pitchBendSemis = semitones; }
    /** The parameters as this note hears them */
    ParamSnapshot shape(const ParamSnapshot& params) const noexcept { return shapeForNote(params, midiNote, technique, rungByMethod); }
    /** The samples are about to be replaced */
    void dropSamples() noexcept { for (auto& slot : sampleSlots) slot = SampleSlot{}; }

    void setChannel(int newChannel) noexcept { channel = newChannel; }
    int getChannel() const noexcept { return channel; }
    bool isRungByMethod() const noexcept { return rungByMethod; }
    void letGo() noexcept { shaker.noteOff(false); }

    // Renders stereo audio into outL/outR (additive) and reports whether voice remains active
    bool renderNextBlock(float* outL, float* outR, int numSamples,
                         const SampleBank& bank, const ParamSnapshot& params, double hostBpm,
                         uint32_t& outStrikeIncrements, float& outLastStrikeVel,
                         float& outShakeEnergy, bool& outHeld) noexcept;

    bool isActive() const noexcept { return active; }
    int getMidiNote() const noexcept { return midiNote; }
    int getVisualBellIndex() const noexcept { return visualBellIndex; }
    uint64_t getAge() const noexcept { return noteAge; }
    int getTotalStrikes() const noexcept { return shaker.getTotalStrikesFired(); }

private:
    struct SampleSlot
    {
        bool playing = false;
        double position = 0.0;
        double rate = 1.0;
        float gain = 0.0f;
        float softGain = 0.0f;
        float hardGain = 0.0f;
        float env = 1.0f;
        float attackEnv = 0.0f;
        float attackStep = 0.1f;
        float fadeOut = 0.0f; // >0 when crossfading out
        const float* softData = nullptr;
        const float* hardData = nullptr;
        int numSamples = 0;
    };

    struct PartialOsc
    {
        // Stereo damped complex phasor pair (re/im)
        float reL = 0.0f, imL = 0.0f;
        float reR = 0.0f, imR = 0.0f;
        float cosL = 1.0f, sinL = 0.0f;
        float cosR = 1.0f, sinR = 0.0f;
        float decayStep = 0.9999f;
        float ratio = 1.0f;
        float amp = 0.0f;
        bool enabled = false;

        // Fast-decaying bell-metal transient sparkle layer (keeps strike crisp and unified!)
        float sparkReL = 0.0f, sparkImL = 0.0f;
        float sparkReR = 0.0f, sparkImR = 0.0f;
        float sparkDecay = 0.999f;
    };

    struct ShimmerMode
    {
        float re = 0.0f, im = 0.0f;
        float cosW = 1.0f, sinW = 0.0f;
        float decayStep = 0.999f;
        float attackEnv = 0.0f;
        float attackStep = 0.05f;
        float targetAmp = 0.0f;
        int delaySamples = 0;
        bool active = false;
    };

    float nextUnitRand() noexcept;
    void setupPartials(const ParamSnapshot& params, float velocity) noexcept;
    void exciteModal(float velocity, const ParamSnapshot& params, bool isInitial) noexcept;
    void triggerExciter(float velocity, const ParamSnapshot& params, bool isInitial) noexcept;

    double sampleRate = 48000.0;
    bool active = false;
    int midiNote = -1;
    int visualBellIndex = 0;
    uint64_t noteAge = 0;
    float baseFreqHz = 440.0f;
    float pitchBendSemis = 0.0f;
    float currentVelocity = 0.8f;
    Technique technique = Technique::Ring;
    bool rungByMethod = false;
    int channel = 0; // MIDI channel with MPE on, otherwise 0

    // The padded table under a martellato
    float thumpEnv = 0.0f, thumpDecay = 0.99f, thumpPhase = 0.0f, thumpStep = 0.0f, thumpNoise = 0.0f;

    // Echo: the ringing bell is touched to the table again and again
    double samplesToTouch = 0.0;
    float echoLevel = 1.0f, echoGain = 1.0f;
    int touchSamples = 0;
    int strikeCounter = 0;

    ShakingEngine shaker;

    // 2 sample slots for overlap without clicking on rapid shakes
    std::array<SampleSlot, 2> sampleSlots;
    int nextSampleSlot = 0;

    // 12 stereo modal partial resonators + smooth Hertzian contact pulse injection
    std::array<PartialOsc, kNumPartials> partials;
    std::array<float, kNumPartials> partialInjectL {};
    std::array<float, kNumPartials> partialInjectR {};
    std::array<float, kNumPartials> sparkInjectL {};
    std::array<float, kNumPartials> sparkInjectR {};
    std::array<float, kNumPartials> partialSign {};
    double contactProgress = 1.0;
    double contactStep = 0.01;

    float attackEnv = 0.0f;
    float attackRate = 1.0f;
    float pitchDroopEnv = 0.0f;
    float pitchDroopCoeff = 0.999f;

    // Subtle integrated clapper contact body
    bool clapperActive = false;
    bool clapperIsBowed = false;
    float clapperTime = 0.0f;
    float clapperTau = 0.002f;
    float clapperGain = 0.0f;
    float clapperNoiseGain = 0.0f;
    float clapBandF = 0.1f;
    float clapBandQ = 0.4f;
    float clapIc1 = 0.0f;
    float clapIc2 = 0.0f;
    float clapMode1Re = 0.0f, clapMode1Im = 0.0f, clapMode1Cos = 1.0f, clapMode1Sin = 0.0f, clapMode1Decay = 0.99f;

    // Pitch-locked harmonic shimmer (replaces detached jingle beeps)
    std::array<ShimmerMode, kNumShimmerModes> shimmerModes;

    // Coupled Swinging-Bell Doppler Effect (Vibrato + Distance Tremolo + Air Warmth)
    std::array<float, kDopplerDelaySize> dopplerBufL {};
    std::array<float, kDopplerDelaySize> dopplerBufR {};
    int dopplerWrite = 0;
    float dopplerPhase = 0.0f;
    float dopplerAirLpL = 0.0f;
    float dopplerAirLpR = 0.0f;

    uint32_t noiseRng = 0x98765431u;

    // Per-voice filter & stereo pan
    juce::dsp::StateVariableTPTFilter<float> svfFilter;
    float tiltLp = 0.0f;
    float basePan = 0.0f;
    float currentPanSwing = 0.0f;
    float strikePanJitter = 0.0f;
    float handDampEnv = 1.0f;
    int silenceCounter = 0;

    // Cached parameters to refresh partial coeffs smoothly
    int cachedMaterial = -1;
    float cachedInharm = -1.0f;
    float cachedTierce = -99.0f;
    float cachedWarbleDepth = -1.0f;
    float cachedWarbleRate = -1.0f;
    float cachedModalDecay = -1.0f;
    float cachedHfDamp = -1.0f;
    float cachedPitchBend = -99.0f;
    int cachedBellSet = -1;
};

} // namespace BellRoom
