#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

namespace BellRoom
{

namespace ParamIDs
{
    // Master / Stage
    inline constexpr const char* masterGain      = "master_gain";
    inline constexpr const char* bellCount       = "bell_count";
    inline constexpr const char* lighting        = "lighting";
    inline constexpr const char* baseOctave      = "base_octave";
    inline constexpr const char* tuningMode      = "tuning_mode";
    inline constexpr const char* voiceLimit      = "voice_limit";

    // Shaking Engine
    inline constexpr const char* shakeSource     = "shake_source";
    inline constexpr const char* shakeAlgo       = "shake_algo";
    inline constexpr const char* shakeRate       = "shake_rate";
    inline constexpr const char* shakeSync       = "shake_sync";
    inline constexpr const char* shakeDiv        = "shake_div";
    inline constexpr const char* shakeMaxCount   = "shake_max_count";
    inline constexpr const char* shakeIntensity  = "shake_intensity";
    inline constexpr const char* shakeHumanize   = "shake_humanize";
    inline constexpr const char* shakeTaper      = "shake_taper";
    inline constexpr const char* handDamp        = "hand_damp";

    // Bell Forge - Sample & Morph
    inline constexpr const char* sampleBank        = "sample_bank";
    inline constexpr const char* sampleMix         = "sample_mix";
    inline constexpr const char* strikeHardness    = "strike_hardness";
    inline constexpr const char* samplePitchOffset = "sample_pitch_offset";
    inline constexpr const char* sampleDecay       = "sample_decay";

    // Bell Forge - Physical Modal
    inline constexpr const char* materialPreset  = "material_preset";
    inline constexpr const char* inharmonicity   = "inharmonicity";
    inline constexpr const char* tierceTune      = "tierce_tune";
    inline constexpr const char* humLevel        = "hum_level";
    inline constexpr const char* brightness      = "brightness";
    inline constexpr const char* warbleDepth     = "warble_depth";
    inline constexpr const char* warbleRate      = "warble_rate";
    inline constexpr const char* modalDecay      = "modal_decay";
    inline constexpr const char* hfDamp          = "hf_damp";
    inline constexpr const char* pitchDrop       = "pitch_drop";
    inline constexpr const char* partial1        = "partial_1";
    inline constexpr const char* partial2        = "partial_2";
    inline constexpr const char* partial3        = "partial_3";
    inline constexpr const char* partial4        = "partial_4";
    inline constexpr const char* partial5        = "partial_5";
    inline constexpr const char* partial6        = "partial_6";
    inline constexpr const char* partial7        = "partial_7";
    inline constexpr const char* partial8        = "partial_8";

    // Bell Forge - Clapper & Exciter
    inline constexpr const char* clapperType     = "clapper_type";
    inline constexpr const char* clapperLevel    = "clapper_level";
    inline constexpr const char* attackMs        = "attack_ms";
    inline constexpr const char* jingleAmount    = "jingle_amount";
    inline constexpr const char* sympathy        = "sympathy";

    // Bell Forge - Filter, Drive & Space
    inline constexpr const char* filterMode      = "filter_mode";
    inline constexpr const char* filterCutoff    = "filter_cutoff";
    inline constexpr const char* filterRes       = "filter_res";
    inline constexpr const char* filterVel       = "filter_vel";
    inline constexpr const char* saturation      = "saturation";
    inline constexpr const char* stereoWidth     = "stereo_width";
    inline constexpr const char* reverbMix       = "reverb_mix";
    inline constexpr const char* reverbSize      = "reverb_size";
    inline constexpr const char* reverbDecay     = "reverb_decay";
    inline constexpr const char* reverbDamp      = "reverb_damp";
    inline constexpr const char* reverbPredelay  = "reverb_predelay";
    inline constexpr const char* reverbShimmer   = "reverb_shimmer";
    inline constexpr const char* limiterOn       = "limiter_on";

    // Bell Motion (Coupled Vibrato + Tremolo Doppler)
    inline constexpr const char* dopplerAmount   = "doppler_amount";
    inline constexpr const char* dopplerRate     = "doppler_rate";
    inline constexpr const char* dopplerMix      = "doppler_mix";

    // Virtual Microphone & Room Acoustics
    inline constexpr const char* micDistance     = "mic_distance";
    inline constexpr const char* micPan          = "mic_pan";
    inline constexpr const char* micHeight       = "mic_height";
    inline constexpr const char* micConfig       = "mic_config";
    inline constexpr const char* roomSurface     = "room_surface";

    // Bell sets, handbell techniques, change ringing and spaces
    inline constexpr const char* bellSet         = "bell_set";
    inline constexpr const char* sizeTracking    = "size_tracking";
    inline constexpr const char* technique       = "technique";
    inline constexpr const char* techniqueKeys   = "technique_keys";
    inline constexpr const char* sympBells       = "symp_bells";
    inline constexpr const char* space           = "space";
    inline constexpr const char* ringMethod      = "ring_method";
    inline constexpr const char* ringStart       = "ring_start";
    inline constexpr const char* ringGap         = "ring_gap";
    inline constexpr const char* ringSync        = "ring_sync";
    inline constexpr const char* ringDiv         = "ring_div";
    inline constexpr const char* ringTenor       = "ring_tenor";
    inline constexpr const char* ringStriking    = "ring_striking";

    // Added after 1.1.0
    inline constexpr const char* filterTilt      = "filter_tilt";
    inline constexpr const char* micFar          = "mic_far";

    inline constexpr std::array<const char*, 8> partialIDs = {
        partial1, partial2, partial3, partial4,
        partial5, partial6, partial7, partial8
    };
}

enum class ShakeSource
{
    SingleStrike = 0,
    Velocity,
    ModWheel,
    PolyAftertouch,
    Hybrid
};

enum class ShakeAlgorithm
{
    NaturalWrist = 0,
    PendulumBounce,
    TremoloRoll,
    Accelerando,
    DoubleTap
};

enum class SampleBankType
{
    Handbell = 0,
    Crystal,
    Bronze
};

enum class MaterialPreset
{
    HandbellBrass = 0,
    CrystalGlass,
    ChurchBronze,
    TubularChime,
    TibetanBowl,
    Celesta,
    Gamelan,
    SleighBell,
    CathedralGong,
    Custom
};

enum class ClapperType
{
    BrassBall = 0,
    HardSteel,
    SoftFelt,
    WoodMallet,
    GlassBead,
    BowedSwell
};

enum class FilterMode
{
    Lowpass = 0,
    Bandpass,
    Highpass,
    Tilt
};

enum class TuningMode
{
    Equal = 0,
    Just,
    Pythagorean,
    Meantone,
    Septimal
};

enum class MicConfig
{
    XYCoincident = 0,
    ORTFStereo,
    SpacedAB,
    MidSide,
    Binaural
};

enum class RoomSurface
{
    WoodParlor = 0,
    StoneChapel,
    ConcertHall,
    VelvetStudio
};

// How a handbell is played. Notes below C1 can choose one from the keyboard, in this order from C0.
enum class Technique
{
    Ring = 0,
    LetVibrate,
    ThumbDamp,
    Pluck,
    Martellato,
    MartellatoLift,
    Mallet,
    MutedMallet,
    Echo,
    TowerSwing,
    Gyro
};
inline constexpr int kNumTechniques = 11;
inline constexpr int kFirstTechniqueKey = 12;

inline float divisionBeats(int divIdx) noexcept
{
    switch (divIdx)
    {
        case 0: return 1.0f;        // 1/4
        case 1: return 0.5f;        // 1/8
        case 2: return 1.0f / 3.0f; // 1/8T
        case 3: return 0.25f;       // 1/16
        case 4: return 1.0f / 6.0f; // 1/16T
        case 5: return 0.125f;      // 1/32
        default: return 0.25f;
    }
}

struct ParamSnapshot
{
    float masterGain = 0.78f;
    int   bellCountChoice = 0; // 0->8, 1->12, 2->16
    int   lighting = 0;
    int   baseOctave = 0;
    int   tuningMode = 0;
    int   voiceLimitChoice = 2; // 0->16, 1->32, 2->48, 3->64

    int   shakeSource = 1;
    int   shakeAlgo = 0;
    float shakeRate = 7.5f;
    bool  shakeSync = false;
    int   shakeDiv = 3; // 1/16
    int   shakeMaxCount = 8;
    float shakeIntensity = 0.75f;
    float shakeHumanize = 0.22f;
    float shakeTaper = -0.35f;
    float handDamp = 0.15f;

    int   sampleBank = 0;
    float sampleMix = 0.60f;
    float strikeHardness = 0.50f;
    float samplePitchOffset = 0.0f;
    float sampleDecay = 4.5f;

    int   materialPreset = 0;
    float inharmonicity = 1.0f;
    float tierceTune = 0.0f;
    float humLevel = 0.35f;
    float brightness = 0.55f;
    float warbleDepth = 0.25f;
    float warbleRate = 2.4f;
    float modalDecay = 4.2f;
    float hfDamp = 0.45f;
    float pitchDrop = -8.0f;
    std::array<float, 8> partials { 0.35f, 1.0f, 0.42f, 0.39f, 0.18f, 0.13f, 0.09f, 0.06f };

    int   clapperType = 0;
    float clapperLevel = 0.35f;
    float attackMs = 2.0f;
    float jingleAmount = 0.12f;
    float sympathy = 0.20f;

    int   filterMode = 0;
    float filterCutoff = 16000.0f;
    float filterRes = 0.10f;
    float filterTilt = 0.30f;
    float filterVel = 0.35f;
    float saturation = 0.10f;
    float stereoWidth = 1.0f;
    float reverbMix = 0.35f;
    float reverbSize = 0.55f;
    float reverbDecay = 2.4f;
    float reverbDamp = 0.40f;
    float reverbPredelay = 12.0f;
    float reverbShimmer = 0.0f;
    bool  limiterOn = true;

    float dopplerAmount = 0.28f;
    float dopplerRate = 2.2f;
    float dopplerMix = 0.0f; // -1 = pure vibrato, 0 = natural coupled Doppler, +1 = pure tremolo

    float micDistance = 1.35f;
    float micFar = 0.0f; // further back than the 6 m that the distance reaches
    float micPan = 0.0f;
    float micHeight = 1.5f;
    int   micConfig = 1;   // ORTF Stereo
    int   roomSurface = 0; // Wood Parlor

    int   bellSet = 0; // 0: as forged
    float sizeTracking = 0.0f;
    int   technique = 0;
    bool  techniqueKeys = false;
    float sympBells = 0.0f;
    int   space = 0; // 0: the room model
    int   ringMethod = 0;
    int   ringStart = 0;
    float ringGap = 220.0f;
    bool  ringSync = false;
    int   ringDiv = 3;
    int   ringTenor = 60;
    float ringStriking = 0.15f;

    // Filled in for a single note by shapeForNote()
    float contactScale = 1.0f;
    float ringLimit = 0.0f;  // seconds; 0 lets the bell ring
    float tableThump = 0.0f; // the bell is struck on the padded table
    float noteLevel = 1.0f;
    bool  echoes = false;

    int getVoiceLimit() const
    {
        switch (voiceLimitChoice)
        {
            case 0: return 16;
            case 1: return 32;
            case 2: return 48;
            default: return 64;
        }
    }

    int getBellCount() const
    {
        switch (bellCountChoice)
        {
            case 1: return 12;
            case 2: return 16;
            default: return 8;
        }
    }
};

/** How far the Tilt filter leans: this much up above the cutoff, and as much down below it */
inline float getTiltDecibels(float tilt, float velocityAmount, float velocity) noexcept
{
    return std::clamp(tilt * 15.0f + velocityAmount * (velocity - 0.6f) * 10.0f, -18.0f, 18.0f);
}

struct ParamPointers
{
    std::atomic<float>* masterGain = nullptr;
    std::atomic<float>* bellCount = nullptr;
    std::atomic<float>* lighting = nullptr;
    std::atomic<float>* baseOctave = nullptr;
    std::atomic<float>* tuningMode = nullptr;
    std::atomic<float>* voiceLimit = nullptr;

    std::atomic<float>* shakeSource = nullptr;
    std::atomic<float>* shakeAlgo = nullptr;
    std::atomic<float>* shakeRate = nullptr;
    std::atomic<float>* shakeSync = nullptr;
    std::atomic<float>* shakeDiv = nullptr;
    std::atomic<float>* shakeMaxCount = nullptr;
    std::atomic<float>* shakeIntensity = nullptr;
    std::atomic<float>* shakeHumanize = nullptr;
    std::atomic<float>* shakeTaper = nullptr;
    std::atomic<float>* handDamp = nullptr;

    std::atomic<float>* sampleBank = nullptr;
    std::atomic<float>* sampleMix = nullptr;
    std::atomic<float>* strikeHardness = nullptr;
    std::atomic<float>* samplePitchOffset = nullptr;
    std::atomic<float>* sampleDecay = nullptr;

    std::atomic<float>* materialPreset = nullptr;
    std::atomic<float>* inharmonicity = nullptr;
    std::atomic<float>* tierceTune = nullptr;
    std::atomic<float>* humLevel = nullptr;
    std::atomic<float>* brightness = nullptr;
    std::atomic<float>* warbleDepth = nullptr;
    std::atomic<float>* warbleRate = nullptr;
    std::atomic<float>* modalDecay = nullptr;
    std::atomic<float>* hfDamp = nullptr;
    std::atomic<float>* pitchDrop = nullptr;
    std::array<std::atomic<float>*, 8> partials {};

    std::atomic<float>* clapperType = nullptr;
    std::atomic<float>* clapperLevel = nullptr;
    std::atomic<float>* attackMs = nullptr;
    std::atomic<float>* jingleAmount = nullptr;
    std::atomic<float>* sympathy = nullptr;

    std::atomic<float>* filterMode = nullptr;
    std::atomic<float>* filterCutoff = nullptr;
    std::atomic<float>* filterRes = nullptr;
    std::atomic<float>* filterVel = nullptr;
    std::atomic<float>* saturation = nullptr;
    std::atomic<float>* stereoWidth = nullptr;
    std::atomic<float>* reverbMix = nullptr;
    std::atomic<float>* reverbSize = nullptr;
    std::atomic<float>* reverbDecay = nullptr;
    std::atomic<float>* reverbDamp = nullptr;
    std::atomic<float>* reverbPredelay = nullptr;
    std::atomic<float>* reverbShimmer = nullptr;
    std::atomic<float>* limiterOn = nullptr;

    std::atomic<float>* dopplerAmount = nullptr;
    std::atomic<float>* dopplerRate = nullptr;
    std::atomic<float>* dopplerMix = nullptr;

    std::atomic<float>* micDistance = nullptr;
    std::atomic<float>* micPan = nullptr;
    std::atomic<float>* micHeight = nullptr;
    std::atomic<float>* micConfig = nullptr;
    std::atomic<float>* roomSurface = nullptr;

    std::atomic<float>* bellSet = nullptr;
    std::atomic<float>* sizeTracking = nullptr;
    std::atomic<float>* technique = nullptr;
    std::atomic<float>* techniqueKeys = nullptr;
    std::atomic<float>* sympBells = nullptr;
    std::atomic<float>* space = nullptr;
    std::atomic<float>* ringMethod = nullptr;
    std::atomic<float>* ringStart = nullptr;
    std::atomic<float>* ringGap = nullptr;
    std::atomic<float>* ringSync = nullptr;
    std::atomic<float>* ringDiv = nullptr;
    std::atomic<float>* ringTenor = nullptr;
    std::atomic<float>* ringStriking = nullptr;
    std::atomic<float>* filterTilt = nullptr;
    std::atomic<float>* micFar = nullptr;

    void bind(juce::AudioProcessorValueTreeState& apvts)
    {
        auto p = [&apvts](const char* id) { return apvts.getRawParameterValue(id); };
        masterGain = p(ParamIDs::masterGain);
        bellCount = p(ParamIDs::bellCount);
        lighting = p(ParamIDs::lighting);
        baseOctave = p(ParamIDs::baseOctave);
        tuningMode = p(ParamIDs::tuningMode);
        voiceLimit = p(ParamIDs::voiceLimit);

        shakeSource = p(ParamIDs::shakeSource);
        shakeAlgo = p(ParamIDs::shakeAlgo);
        shakeRate = p(ParamIDs::shakeRate);
        shakeSync = p(ParamIDs::shakeSync);
        shakeDiv = p(ParamIDs::shakeDiv);
        shakeMaxCount = p(ParamIDs::shakeMaxCount);
        shakeIntensity = p(ParamIDs::shakeIntensity);
        shakeHumanize = p(ParamIDs::shakeHumanize);
        shakeTaper = p(ParamIDs::shakeTaper);
        handDamp = p(ParamIDs::handDamp);

        sampleBank = p(ParamIDs::sampleBank);
        sampleMix = p(ParamIDs::sampleMix);
        strikeHardness = p(ParamIDs::strikeHardness);
        samplePitchOffset = p(ParamIDs::samplePitchOffset);
        sampleDecay = p(ParamIDs::sampleDecay);

        materialPreset = p(ParamIDs::materialPreset);
        inharmonicity = p(ParamIDs::inharmonicity);
        tierceTune = p(ParamIDs::tierceTune);
        humLevel = p(ParamIDs::humLevel);
        brightness = p(ParamIDs::brightness);
        warbleDepth = p(ParamIDs::warbleDepth);
        warbleRate = p(ParamIDs::warbleRate);
        modalDecay = p(ParamIDs::modalDecay);
        hfDamp = p(ParamIDs::hfDamp);
        pitchDrop = p(ParamIDs::pitchDrop);
        for (size_t i = 0; i < 8; ++i)
            partials[i] = p(ParamIDs::partialIDs[i]);

        clapperType = p(ParamIDs::clapperType);
        clapperLevel = p(ParamIDs::clapperLevel);
        attackMs = p(ParamIDs::attackMs);
        jingleAmount = p(ParamIDs::jingleAmount);
        sympathy = p(ParamIDs::sympathy);

        filterMode = p(ParamIDs::filterMode);
        filterCutoff = p(ParamIDs::filterCutoff);
        filterRes = p(ParamIDs::filterRes);
        filterVel = p(ParamIDs::filterVel);
        saturation = p(ParamIDs::saturation);
        stereoWidth = p(ParamIDs::stereoWidth);
        reverbMix = p(ParamIDs::reverbMix);
        reverbSize = p(ParamIDs::reverbSize);
        reverbDecay = p(ParamIDs::reverbDecay);
        reverbDamp = p(ParamIDs::reverbDamp);
        reverbPredelay = p(ParamIDs::reverbPredelay);
        reverbShimmer = p(ParamIDs::reverbShimmer);
        limiterOn = p(ParamIDs::limiterOn);

        dopplerAmount = p(ParamIDs::dopplerAmount);
        dopplerRate = p(ParamIDs::dopplerRate);
        dopplerMix = p(ParamIDs::dopplerMix);

        micDistance = p(ParamIDs::micDistance);
        micPan = p(ParamIDs::micPan);
        micHeight = p(ParamIDs::micHeight);
        micConfig = p(ParamIDs::micConfig);
        roomSurface = p(ParamIDs::roomSurface);

        bellSet = p(ParamIDs::bellSet);
        sizeTracking = p(ParamIDs::sizeTracking);
        technique = p(ParamIDs::technique);
        techniqueKeys = p(ParamIDs::techniqueKeys);
        sympBells = p(ParamIDs::sympBells);
        space = p(ParamIDs::space);
        ringMethod = p(ParamIDs::ringMethod);
        ringStart = p(ParamIDs::ringStart);
        ringGap = p(ParamIDs::ringGap);
        ringSync = p(ParamIDs::ringSync);
        ringDiv = p(ParamIDs::ringDiv);
        ringTenor = p(ParamIDs::ringTenor);
        ringStriking = p(ParamIDs::ringStriking);
        filterTilt = p(ParamIDs::filterTilt);
        micFar = p(ParamIDs::micFar);
    }

    ParamSnapshot read() const
    {
        ParamSnapshot s;
        auto load = [](std::atomic<float>* a, float fallback) { return a ? a->load(std::memory_order_relaxed) : fallback; };

        s.masterGain = load(masterGain, 78.0f) * 0.01f;
        s.bellCountChoice = static_cast<int>(load(bellCount, 0.0f));
        s.lighting = static_cast<int>(load(lighting, 0.0f));
        s.baseOctave = static_cast<int>(load(baseOctave, 0.0f));
        s.tuningMode = static_cast<int>(load(tuningMode, 0.0f));
        s.voiceLimitChoice = static_cast<int>(load(voiceLimit, 2.0f));

        s.shakeSource = static_cast<int>(load(shakeSource, 1.0f));
        s.shakeAlgo = static_cast<int>(load(shakeAlgo, 0.0f));
        s.shakeRate = load(shakeRate, 7.5f);
        s.shakeSync = load(shakeSync, 0.0f) >= 0.5f;
        s.shakeDiv = static_cast<int>(load(shakeDiv, 3.0f));
        s.shakeMaxCount = static_cast<int>(load(shakeMaxCount, 8.0f));
        s.shakeIntensity = load(shakeIntensity, 75.0f) * 0.01f;
        s.shakeHumanize = load(shakeHumanize, 22.0f) * 0.01f;
        s.shakeTaper = load(shakeTaper, -35.0f) * 0.01f;
        s.handDamp = load(handDamp, 15.0f) * 0.01f;

        s.sampleBank = static_cast<int>(load(sampleBank, 0.0f));
        s.sampleMix = load(sampleMix, 60.0f) * 0.01f;
        s.strikeHardness = load(strikeHardness, 50.0f) * 0.01f;
        s.samplePitchOffset = load(samplePitchOffset, 0.0f);
        s.sampleDecay = load(sampleDecay, 4.5f);

        s.materialPreset = static_cast<int>(load(materialPreset, 0.0f));
        s.inharmonicity = load(inharmonicity, 1.0f);
        s.tierceTune = load(tierceTune, 0.0f);
        s.humLevel = load(humLevel, 35.0f) * 0.01f;
        s.brightness = load(brightness, 55.0f) * 0.01f;
        s.warbleDepth = load(warbleDepth, 25.0f) * 0.01f;
        s.warbleRate = load(warbleRate, 2.4f);
        s.modalDecay = load(modalDecay, 4.2f);
        s.hfDamp = load(hfDamp, 45.0f) * 0.01f;
        s.pitchDrop = load(pitchDrop, -8.0f);
        for (size_t i = 0; i < 8; ++i)
            s.partials[i] = load(partials[i], 50.0f) * 0.01f;

        s.clapperType = static_cast<int>(load(clapperType, 0.0f));
        s.clapperLevel = load(clapperLevel, 35.0f) * 0.01f;
        s.attackMs = load(attackMs, 2.0f);
        s.jingleAmount = load(jingleAmount, 12.0f) * 0.01f;
        s.sympathy = load(sympathy, 20.0f) * 0.01f;

        s.filterMode = static_cast<int>(load(filterMode, 0.0f));
        s.filterCutoff = load(filterCutoff, 16000.0f);
        s.filterRes = load(filterRes, 10.0f) * 0.01f;
        s.filterVel = load(filterVel, 35.0f) * 0.01f;
        s.saturation = load(saturation, 10.0f) * 0.01f;
        s.stereoWidth = load(stereoWidth, 100.0f) * 0.01f;
        s.reverbMix = load(reverbMix, 35.0f) * 0.01f;
        s.reverbSize = load(reverbSize, 55.0f) * 0.01f;
        s.reverbDecay = load(reverbDecay, 2.4f);
        s.reverbDamp = load(reverbDamp, 40.0f) * 0.01f;
        s.reverbPredelay = load(reverbPredelay, 12.0f);
        s.reverbShimmer = load(reverbShimmer, 0.0f) * 0.01f;
        s.limiterOn = load(limiterOn, 1.0f) >= 0.5f;

        s.dopplerAmount = load(dopplerAmount, 28.0f) * 0.01f;
        s.dopplerRate = load(dopplerRate, 2.2f);
        s.dopplerMix = load(dopplerMix, 0.0f) * 0.01f;

        s.micDistance = load(micDistance, 1.35f);
        s.micPan = load(micPan, 0.0f);
        s.micHeight = load(micHeight, 1.5f);
        s.micConfig = static_cast<int>(load(micConfig, 1.0f));
        s.roomSurface = static_cast<int>(load(roomSurface, 0.0f));

        s.bellSet = static_cast<int>(load(bellSet, 0.0f));
        s.sizeTracking = load(sizeTracking, 0.0f) * 0.01f;
        s.technique = static_cast<int>(load(technique, 0.0f));
        s.techniqueKeys = load(techniqueKeys, 0.0f) >= 0.5f;
        s.sympBells = load(sympBells, 0.0f) * 0.01f;
        s.space = static_cast<int>(load(space, 0.0f));
        s.ringMethod = static_cast<int>(load(ringMethod, 0.0f));
        s.ringStart = static_cast<int>(load(ringStart, 0.0f));
        s.ringGap = load(ringGap, 220.0f);
        s.ringSync = load(ringSync, 0.0f) >= 0.5f;
        s.ringDiv = static_cast<int>(load(ringDiv, 3.0f));
        s.ringTenor = static_cast<int>(load(ringTenor, 60.0f));
        s.ringStriking = load(ringStriking, 15.0f) * 0.01f;
        s.filterTilt = load(filterTilt, 30.0f) * 0.01f;
        s.micFar = load(micFar, 0.0f);
        return s;
    }
};

// In the order of kRingingMethods (ChangeRinger.h)
inline constexpr std::array<const char*, 22> kRingingMethodNames {
    "Rounds on 6", "Rounds on 8", "Plain Hunt on 6", "Plain Hunt on 8", "Plain Bob Doubles", "Plain Bob Minor",
    "Plain Bob Triples", "Plain Bob Major", "Plain Bob Royal", "Plain Bob Maximus", "Grandsire Doubles", "Grandsire Triples",
    "Grandsire Caters", "Stedman Doubles", "Stedman Triples", "Kent Treble Bob Minor", "Kent Treble Bob Major",
    "Cambridge Surprise Minor", "Cambridge Surprise Major", "London Surprise Minor", "Yorkshire Surprise Major", "Bristol Surprise Major"
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using API = juce::AudioParameterInt;
    using APC = juce::AudioParameterChoice;
    using APB = juce::AudioParameterBool;
    using NR  = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    auto addF = [&](const char* id, const char* name, float minV, float maxV, float step, float defV, float skew = 1.0f, const char* unit = "")
    {
        NR range(minV, maxV, step, skew);
        // As many decimals as the steps have, and never "-0.0"
        const int places = step >= 1.0f ? 0 : step >= 0.1f ? 1 : 2;
        auto write = [places](float value, int length)
        {
            auto text = places == 0 ? juce::String(juce::roundToInt(value)) : juce::String(value, places);
            if (!text.containsAnyOf("123456789"))
                text = text.trimCharactersAtStart("-");
            return length > 0 ? text.substring(0, length) : text;
        };
        params.push_back(std::make_unique<APF>(juce::ParameterID{ id, 1 }, name, range, defV,
                                               juce::AudioParameterFloatAttributes().withLabel(unit).withStringFromValueFunction(write)));
    };
    auto addC = [&](const char* id, const char* name, const juce::StringArray& choices, int defIdx)
    {
        params.push_back(std::make_unique<APC>(juce::ParameterID{ id, 1 }, name, choices, defIdx));
    };
    auto addI = [&](const char* id, const char* name, int minV, int maxV, int defV)
    {
        params.push_back(std::make_unique<API>(juce::ParameterID{ id, 1 }, name, minV, maxV, defV));
    };
    auto addB = [&](const char* id, const char* name, bool defV)
    {
        params.push_back(std::make_unique<APB>(juce::ParameterID{ id, 1 }, name, defV));
    };

    // Master / Stage
    addF(ParamIDs::masterGain, "Master Gain", 0.0f, 100.0f, 0.1f, 78.0f, 1.0f, "%");
    addC(ParamIDs::bellCount, "Bell Count", { "8 Bells", "12 Bells", "16 Bells" }, 0);
    addC(ParamIDs::lighting, "Room Lighting", { "Window Day", "Evening Lamp" }, 0);
    addI(ParamIDs::baseOctave, "Base Octave", -2, 2, 0);
    addC(ParamIDs::tuningMode, "Tuning System", { "Equal Temperament", "Just Intonation", "Pythagorean", "Quarter-Comma Meantone", "Septimal Just" }, 0);
    addC(ParamIDs::voiceLimit, "Voice Limit", { "16", "32", "48", "64" }, 2);

    // Shaking Engine
    addC(ParamIDs::shakeSource, "Shake Source", { "Single Strike", "Velocity", "Mod Wheel", "Poly Aftertouch", "Hybrid" }, 1);
    addC(ParamIDs::shakeAlgo, "Shake Algorithm", { "Natural Wrist", "Pendulum Bounce", "Tremolo Roll", "Accelerando", "Double-Tap" }, 0);
    addF(ParamIDs::shakeRate, "Shake Rate", 1.5f, 22.0f, 0.05f, 7.5f, 0.55f, "Hz");
    addB(ParamIDs::shakeSync, "Tempo Sync", false);
    addC(ParamIDs::shakeDiv, "Sync Division", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3);
    addI(ParamIDs::shakeMaxCount, "Max Shakes", 1, 16, 8);
    addF(ParamIDs::shakeIntensity, "Shake Intensity", 0.0f, 100.0f, 0.1f, 75.0f, 1.0f, "%");
    addF(ParamIDs::shakeHumanize, "Humanize", 0.0f, 100.0f, 0.1f, 22.0f, 1.0f, "%");
    addF(ParamIDs::shakeTaper, "Shake Taper", -100.0f, 50.0f, 0.5f, -35.0f, 1.0f, "%");
    addF(ParamIDs::handDamp, "Hand Damp", 0.0f, 100.0f, 0.1f, 15.0f, 1.0f, "%");

    // Sample & Morph
    addC(ParamIDs::sampleBank, "Sample Bank", { "Handbell", "Crystal", "Bronze" }, 0);
    addF(ParamIDs::sampleMix, "Sample / Modal Mix", 0.0f, 100.0f, 0.1f, 60.0f, 1.0f, "%");
    addF(ParamIDs::strikeHardness, "Strike Hardness", 0.0f, 100.0f, 0.1f, 50.0f, 1.0f, "%");
    addF(ParamIDs::samplePitchOffset, "Sample Pitch Offset", -12.0f, 12.0f, 0.01f, 0.0f, 1.0f, "st");
    addF(ParamIDs::sampleDecay, "Sample Decay", 0.15f, 10.0f, 0.01f, 4.5f, 0.45f, "s");

    // Physical Modal
    addC(ParamIDs::materialPreset, "Material Geometry", {
        "Handbell Brass", "Crystal Glass", "Church Bronze", "Tubular Chime",
        "Tibetan Bowl", "Celesta", "Gamelan", "Sleigh Bell", "Cathedral Gong", "Custom"
    }, 0);
    addF(ParamIDs::inharmonicity, "Inharmonicity", 0.50f, 1.80f, 0.005f, 1.00f);
    addF(ParamIDs::tierceTune, "Tierce Minor/Major", -1.0f, 1.0f, 0.01f, 0.0f);
    addF(ParamIDs::humLevel, "Hum Sub Level", 0.0f, 150.0f, 0.1f, 35.0f, 1.0f, "%");
    addF(ParamIDs::brightness, "Brightness", 0.0f, 100.0f, 0.1f, 55.0f, 1.0f, "%");
    addF(ParamIDs::warbleDepth, "Eigenmode Warble", 0.0f, 100.0f, 0.1f, 25.0f, 1.0f, "%");
    addF(ParamIDs::warbleRate, "Warble Rate", 0.2f, 12.0f, 0.05f, 2.4f, 0.5f, "Hz");
    addF(ParamIDs::modalDecay, "Modal Decay", 0.15f, 12.0f, 0.01f, 4.2f, 0.45f, "s");
    addF(ParamIDs::hfDamp, "HF Damping", 0.0f, 100.0f, 0.1f, 45.0f, 1.0f, "%");
    addF(ParamIDs::pitchDrop, "Strike Pitch Droop", -50.0f, 50.0f, 0.1f, -8.0f, 1.0f, "ct");

    constexpr std::array<float, 8> defaultPartials { 35.0f, 100.0f, 42.0f, 39.0f, 18.0f, 13.0f, 9.0f, 6.0f };
    constexpr std::array<const char*, 8> partialNames {
        "Partial 1 (Hum)", "Partial 2 (Prime)", "Partial 3 (Tierce)", "Partial 4 (Quint/Nom)",
        "Partial 5 (Superquint)", "Partial 6 (Upper)", "Partial 7 (Shimmer)", "Partial 8 (Air)"
    };
    for (size_t i = 0; i < 8; ++i)
        addF(ParamIDs::partialIDs[i], partialNames[i], 0.0f, 150.0f, 0.1f, defaultPartials[i], 1.0f, "%");

    // Clapper & Exciter
    addC(ParamIDs::clapperType, "Clapper Type", { "Brass Ball", "Hard Steel", "Soft Felt", "Wood Mallet", "Glass Bead", "Bowed Swell" }, 0);
    addF(ParamIDs::clapperLevel, "Clapper Impact", 0.0f, 100.0f, 0.1f, 35.0f, 1.0f, "%");
    addF(ParamIDs::attackMs, "Attack Time", 0.2f, 600.0f, 0.1f, 2.0f, 0.3f, "ms");
    addF(ParamIDs::jingleAmount, "Metallic Jingle", 0.0f, 100.0f, 0.1f, 12.0f, 1.0f, "%");
    addF(ParamIDs::sympathy, "Sympathetic Resonance", 0.0f, 100.0f, 0.1f, 20.0f, 1.0f, "%");

    // Filter, Drive & Space
    addC(ParamIDs::filterMode, "Filter Mode", { "Lowpass", "Bandpass", "Highpass", "Tilt" }, 0);
    addF(ParamIDs::filterCutoff, "Filter Cutoff", 150.0f, 20000.0f, 1.0f, 16000.0f, 0.3f, "Hz");
    addF(ParamIDs::filterRes, "Filter Resonance", 0.0f, 90.0f, 0.1f, 10.0f, 1.0f, "%");
    addF(ParamIDs::filterVel, "Velocity to Filter", 0.0f, 100.0f, 0.1f, 35.0f, 1.0f, "%");
    addF(ParamIDs::saturation, "Brass Saturation", 0.0f, 100.0f, 0.1f, 10.0f, 1.0f, "%");
    addF(ParamIDs::stereoWidth, "Stereo Table Width", 0.0f, 150.0f, 0.1f, 100.0f, 1.0f, "%");
    addF(ParamIDs::reverbMix, "Reverb Mix", 0.0f, 100.0f, 0.1f, 35.0f, 1.0f, "%");
    addF(ParamIDs::reverbSize, "Room Size", 10.0f, 100.0f, 0.1f, 55.0f, 1.0f, "%");
    addF(ParamIDs::reverbDecay, "Reverb Decay", 0.3f, 12.0f, 0.01f, 2.4f, 0.4f, "s");
    addF(ParamIDs::reverbDamp, "Reverb Damping", 0.0f, 100.0f, 0.1f, 40.0f, 1.0f, "%");
    addF(ParamIDs::reverbPredelay, "Pre-Delay", 0.0f, 80.0f, 0.5f, 12.0f, 1.0f, "ms");
    addF(ParamIDs::reverbShimmer, "Octave Shimmer", 0.0f, 100.0f, 0.1f, 0.0f, 1.0f, "%");
    addB(ParamIDs::limiterOn, "Output Limiter", true);

    // Bell Motion (Doppler)
    addF(ParamIDs::dopplerAmount, "Bell Doppler Motion", 0.0f, 100.0f, 0.1f, 28.0f, 1.0f, "%");
    addF(ParamIDs::dopplerRate, "Swing Rate", 0.3f, 8.0f, 0.05f, 2.2f, 0.5f, "Hz");
    addF(ParamIDs::dopplerMix, "Vib / Trem Mix", -100.0f, 100.0f, 0.5f, 0.0f, 1.0f, "%");

    // Virtual Microphone & Room Acoustics
    addF(ParamIDs::micDistance, "Mic Distance", 0.2f, 6.0f, 0.01f, 1.35f, 0.6f, "m");
    addF(ParamIDs::micPan, "Mic Position X", -1.0f, 1.0f, 0.01f, 0.0f);
    addF(ParamIDs::micHeight, "Mic Height", 0.3f, 3.5f, 0.01f, 1.5f, 1.0f, "m");
    addC(ParamIDs::micConfig, "Mic Configuration", { "XY Coincident", "ORTF Stereo", "Spaced A/B", "Mid-Side", "Binaural" }, 1);
    addC(ParamIDs::roomSurface, "Room Material", { "Wood Parlor", "Stone Chapel", "Concert Hall", "Velvet Studio" }, 0);

    // Added after 1.0.0: new parameters go at the end, so that old projects keep their automation
    addC(ParamIDs::bellSet, "Bell Set", { "As Forged", "English Handbells", "Tower Bells", "Carillon", "Orchestral Chimes",
                                          "Crystal Glasses", "Sleigh Bells", "Cowbells", "Temple Bowls" }, 0);
    addF(ParamIDs::sizeTracking, "Bell Size Tracking", 0.0f, 100.0f, 0.1f, 0.0f, 1.0f, "%");
    addC(ParamIDs::technique, "Handbell Technique", { "Ring", "Let Vibrate", "Thumb Damp", "Pluck", "Martellato", "Martellato Lift",
                                                      "Mallet", "Muted Mallet", "Echo", "Tower Swing", "Gyro" }, 0);
    addB(ParamIDs::techniqueKeys, "Technique Keys", false);
    addF(ParamIDs::sympBells, "Answering Bells", 0.0f, 100.0f, 0.1f, 0.0f, 1.0f, "%");
    addC(ParamIDs::space, "Space", { "Room Model", "Cathedral", "Village Church", "Ringing Chamber", "Stone Cistern", "My Impulse" }, 0);
    juce::StringArray methods { "Off" };
    for (const auto* name : kRingingMethodNames)
        methods.add(name);
    addC(ParamIDs::ringMethod, "Ringing Method", methods, 0);
    addC(ParamIDs::ringStart, "Ringing Starts", { "With the Host", "While Keys Are Held", "At Once" }, 1);
    addF(ParamIDs::ringGap, "Time Between Bells", 60.0f, 800.0f, 1.0f, 220.0f, 0.6f, "ms");
    addB(ParamIDs::ringSync, "Ringing Tempo Sync", false);
    addC(ParamIDs::ringDiv, "Ringing Division", { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 3);
    params.push_back(std::make_unique<API>(juce::ParameterID{ ParamIDs::ringTenor, 1 }, "Tenor Note", 36, 84, 60,
        juce::AudioParameterIntAttributes()
            .withStringFromValueFunction([](int note, int) { return juce::MidiMessage::getMidiNoteName(note, true, true, 4); })
            .withValueFromStringFunction([](const juce::String& text)
            {
                // "C4", "F#3", "Bb2" or the number of the note
                const auto t = text.trim().toLowerCase();
                const int step = juce::String("c d ef g a b").indexOfChar(t[0]);
                if (t.isEmpty() || step < 0 || t[0] == ' ')
                    return t.getIntValue();
                const int shift = t[1] == '#' ? 1 : t[1] == 'b' ? -1 : 0;
                return (t.substring(shift != 0 ? 2 : 1).getIntValue() + 1) * 12 + step + shift;
            })));
    addF(ParamIDs::ringStriking, "Uneven Striking", 0.0f, 100.0f, 0.1f, 15.0f, 1.0f, "%");

    // Added after 1.1.0
    auto addLater = [&](const char* id, const char* name, float minV, float maxV, float step, float defV, const char* unit)
    {
        params.push_back(std::make_unique<APF>(juce::ParameterID{ id, 2 }, name, NR(minV, maxV, step), defV, juce::AudioParameterFloatAttributes().withLabel(unit)));
    };
    addLater(ParamIDs::filterTilt, "Filter Tilt", -100.0f, 100.0f, 0.1f, 30.0f, "%");
    addLater(ParamIDs::micFar, "Mic Beyond 6 m", 0.0f, 15.0f, 0.01f, 0.0f, "m");

    return { params.begin(), params.end() };
}

} // namespace BellRoom
