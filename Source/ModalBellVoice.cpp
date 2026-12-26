#include "ModalBellVoice.h"

namespace BellRoom
{

namespace
{
    constexpr double kTwoPi = 6.28318530717958647692;
    constexpr double kPi    = 3.14159265358979323846;
    constexpr float kSilent = 0.0002f; // the level of a partial that is turned right down

    inline float readCircularLinear(const std::array<float, ModalBellVoice::kDopplerDelaySize>& buf,
                                    int writeIdx, float delaySamples) noexcept
    {
        float pos = static_cast<float>(writeIdx) - delaySamples;
        while (pos < 0.0f) pos += static_cast<float>(ModalBellVoice::kDopplerDelaySize);
        while (pos >= static_cast<float>(ModalBellVoice::kDopplerDelaySize)) pos -= static_cast<float>(ModalBellVoice::kDopplerDelaySize);
        const int i0 = static_cast<int>(pos);
        const int i1 = (i0 + 1) & (ModalBellVoice::kDopplerDelaySize - 1);
        const float frac = pos - static_cast<float>(i0);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }
}

const ModalBellVoice::MaterialSpec& ModalBellVoice::getMaterialSpec(int idx) noexcept
{
    static constexpr std::array<MaterialSpec, kNumMaterials> specs {{
        // 0: Handbell Brass
        {{ 0.50f, 1.00f, 1.198f, 2.00f, 2.76f, 4.07f, 5.43f, 6.80f, 8.21f, 9.68f, 11.15f, 12.60f },
         { 0.28f, 1.00f, 0.24f,  0.42f, 0.22f, 0.14f, 0.09f, 0.06f, 0.04f, 0.025f, 0.015f, 0.01f }},
        // 1: Crystal Glass
        {{ 0.50f, 1.00f, 1.25f,  2.00f, 3.00f, 4.13f, 6.20f, 7.85f, 9.40f, 11.00f, 12.60f, 14.10f },
         { 0.10f, 1.00f, 0.16f,  0.28f, 0.15f, 0.09f, 0.06f, 0.04f, 0.025f, 0.015f, 0.01f, 0.008f }},
        // 2: Church Bronze
        {{ 0.50f, 1.00f, 1.20f,  1.50f, 2.00f, 2.76f, 4.07f, 5.43f, 6.95f, 8.50f, 10.10f, 11.80f },
         { 0.48f, 1.00f, 0.36f,  0.32f, 0.52f, 0.32f, 0.18f, 0.12f, 0.08f, 0.05f, 0.03f, 0.02f }},
        // 3: Tubular Chime
        {{ 0.50f, 1.00f, 1.49f,  2.00f, 2.98f, 3.89f, 4.92f, 6.10f, 7.35f, 8.65f, 9.95f, 11.30f },
         { 0.36f, 1.00f, 0.50f,  0.40f, 0.26f, 0.16f, 0.10f, 0.06f, 0.04f, 0.025f, 0.015f, 0.01f }},
        // 4: Tibetan Singing Bowl
        {{ 0.50f, 1.00f, 1.18f,  2.78f, 5.21f, 8.05f, 11.2f, 14.5f, 17.8f, 21.1f, 24.4f, 27.6f },
         { 0.72f, 1.00f, 0.35f,  0.34f, 0.18f, 0.09f, 0.04f, 0.02f, 0.01f, 0.005f, 0.003f, 0.002f }},
        // 5: Celesta
        {{ 0.50f, 1.00f, 1.26f,  2.00f, 3.00f, 4.00f, 5.01f, 6.02f, 7.04f, 8.07f, 9.10f, 10.15f },
         { 0.12f, 1.00f, 0.18f,  0.24f, 0.12f, 0.08f, 0.05f, 0.03f, 0.02f, 0.012f, 0.008f, 0.005f }},
        // 6: Gamelan Metallophone
        {{ 0.50f, 1.00f, 1.38f,  2.42f, 3.65f, 4.98f, 6.32f, 7.75f, 9.20f, 10.6f, 12.1f, 13.5f },
         { 0.26f, 1.00f, 0.44f,  0.42f, 0.30f, 0.18f, 0.12f, 0.08f, 0.05f, 0.03f, 0.02f, 0.01f }},
        // 7: Sleigh Bell
        {{ 0.50f, 1.00f, 1.24f,  2.18f, 3.31f, 4.62f, 6.12f, 7.74f, 9.45f, 11.2f, 13.0f, 14.8f },
         { 0.08f, 0.85f, 0.48f,  0.65f, 0.70f, 0.58f, 0.45f, 0.36f, 0.25f, 0.18f, 0.12f, 0.08f }},
        // 8: Cathedral Gong
        {{ 0.50f, 1.00f, 1.16f,  1.41f, 1.88f, 2.39f, 3.12f, 3.98f, 4.95f, 6.04f, 7.22f, 8.51f },
         { 0.95f, 0.90f, 0.72f,  0.64f, 0.55f, 0.44f, 0.34f, 0.26f, 0.18f, 0.12f, 0.08f, 0.05f }},
        // 9: Custom
        {{ 0.50f, 1.00f, 1.20f,  2.00f, 2.76f, 4.00f, 5.40f, 6.80f, 8.15f, 9.50f, 10.85f, 12.20f },
         { 0.35f, 1.00f, 0.42f,  0.39f, 0.18f, 0.13f, 0.09f, 0.06f, 0.04f, 0.03f, 0.02f, 0.01f }}
    }};
    return specs[std::clamp(idx, 0, kNumMaterials - 1)];
}

float ModalBellVoice::nextUnitRand() noexcept
{
    noiseRng = noiseRng * 1664525u + 1013904223u;
    return static_cast<float>((noiseRng >> 8) & 0x00FFFFFF) / static_cast<float>(0x01000000);
}

void ModalBellVoice::prepare(double newSampleRate) noexcept
{
    sampleRate = std::max(8000.0, newSampleRate);
    shaker.prepare(sampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = 512;
    spec.numChannels = 2;
    svfFilter.prepare(spec);
    reset();
}

void ModalBellVoice::reset() noexcept
{
    active = false;
    midiNote = -1;
    visualBellIndex = 0;
    strikeCounter = 0;
    shaker.reset();
    for (auto& slot : sampleSlots)
        slot = SampleSlot{};
    for (auto& p : partials)
        p = PartialOsc{};
    partialInjectL.fill(0.0f);
    partialInjectR.fill(0.0f);
    sparkInjectL.fill(0.0f);
    sparkInjectR.fill(0.0f);
    partialSign.fill(1.0f);
    contactProgress = 1.0;
    attackEnv = 0.0f;
    pitchDroopEnv = 0.0f;

    bowActive = false;
    bowIc1 = bowIc2 = 0.0f;
    knock.reset();
    table.reset();
    bouncesLeft = 0;
    shelfLow = onsetGain = 0.0f;
    for (auto& s : shimmerModes)
        s = ShimmerMode{};

    dopplerBufL.fill(0.0f);
    dopplerBufR.fill(0.0f);
    dopplerWrite = 0;
    dopplerPhase = 0.0f;
    dopplerAirLpL = dopplerAirLpR = 0.0f;

    tiltLowL = tiltLowR = 0.0f;
    strikePanJitter = 0.0f;
    handDampEnv = 1.0f;
    silenceCounter = 0;
    svfFilter.reset();
    cachedMaterial = -1;
}

void ModalBellVoice::startNote(int midiNoteNumber, float targetFrequencyHz, float velocity,
                               int visualBellIdx, uint64_t ageCounter,
                               const SampleBank& bank, const ParamSnapshot& hostParams,
                               Technique howToPlay, bool rung, bool written) noexcept
{
    active = true;
    midiNote = midiNoteNumber;
    technique = howToPlay;
    rungByMethod = rung;
    asWritten = written;
    channel = 0;
    const ParamSnapshot params = shape(hostParams);
    knock.reset();
    table.reset();
    bouncesLeft = 0;
    shelfLow = onsetGain = 0.0f;
    echoLevel = echoGain = 1.0f;
    samplesToTouch = 0.0;
    touchSamples = 0;
    visualBellIndex = visualBellIdx;
    noteAge = ageCounter;
    baseFreqHz = std::max(20.0f, targetFrequencyHz);
    currentVelocity = std::clamp(velocity, 0.02f, 1.0f);
    strikeCounter = 0;
    handDampEnv = 1.0f;
    silenceCounter = 0;

    const float noteOffsetPan = (static_cast<float>(visualBellIdx % 4) - 1.5f) * 0.18f;
    basePan = std::clamp(noteOffsetPan, -0.6f, 0.6f);
    currentPanSwing = 0.0f;

    for (auto& slot : sampleSlots)
        slot = SampleSlot{};
    for (auto& p : partials)
        p = PartialOsc{};
    partialInjectL.fill(0.0f);
    partialInjectR.fill(0.0f);
    sparkInjectL.fill(0.0f);
    sparkInjectR.fill(0.0f);
    contactProgress = 1.0;

    bowActive = false;
    bowIc1 = bowIc2 = 0.0f;
    for (auto& s : shimmerModes)
        s = ShimmerMode{};

    dopplerBufL.fill(0.0f);
    dopplerBufR.fill(0.0f);
    dopplerWrite = 0;
    dopplerAirLpL = dopplerAirLpR = 0.0f;

    svfFilter.reset();
    tiltLowL = tiltLowR = 0.0f;
    cachedMaterial = -1;

    const uint32_t seed = static_cast<uint32_t>((ageCounter * 2654435761ull) ^ static_cast<uint64_t>(midiNoteNumber * 7919) ^ 0x517cc1b7u);
    noiseRng = (seed == 0u) ? 0xACE12345u : seed;
    dopplerPhase = nextUnitRand() * static_cast<float>(kTwoPi);
    shaker.noteOn(currentVelocity, seed);

    firstVelocity = currentVelocity;
    setupPartials(params, currentVelocity, false);
    triggerStrike(currentVelocity, bank, params, true);
}

void ModalBellVoice::setupPartials(const ParamSnapshot& params, float velocity, bool ringing) noexcept
{
    const auto& forged = getMaterialSpec(params.materialPreset);
    const BellSet* set = params.bellSet > 0 ? &getBellSet(params.bellSet) : nullptr;
    const auto& ratios = set != nullptr ? set->ratios : forged.ratios;
    const auto& baseAmps = set != nullptr ? set->amps : forged.baseAmps;
    const float bendMul = std::pow(2.0f, pitchBendSemis / 12.0f);
    const float nyquistLimit = static_cast<float>(sampleRate * 0.45);

    std::array<float, kNumPartials> before {};
    for (int k = 0; k < kNumPartials; ++k)
        before[k] = partials[k].enabled ? partials[k].amp : 0.0f;

    for (int k = 0; k < kNumPartials; ++k)
    {
        float ratio = ratios[k];
        if (k == 2 && (set == nullptr || set->hasTierce))
        {
            const float targetMinor = 1.148f;
            const float targetMajor = 1.298f;
            if (params.tierceTune < 0.0f)
                ratio = ratio + (targetMinor - ratio) * (-params.tierceTune);
            else
                ratio = ratio + (targetMajor - ratio) * params.tierceTune;
        }
        else if (k > 0)
        {
            ratio = std::pow(ratio, params.inharmonicity);
        }
        if (set != nullptr && k != 1)
            ratio *= std::exp2(getBellOffsetCents(params.bellSet, midiNote, k, set->individualityCents) / 1200.0f);

        partials[k].ratio = ratio;

        const float freqHz = baseFreqHz * bendMul * ratio;
        if (freqHz <= 12.0f || freqHz >= nyquistLimit)
        {
            partials[k].enabled = false;
            partials[k].amp = 0.0f;
            continue;
        }

        float sculptGain = (k < 8) ? params.partials[k] : (params.partials[7] * 0.65f);
        if (k == 0)
            sculptGain = std::max(sculptGain, 0.1f) * (0.4f + 0.9f * params.humLevel);

        const float brightTilt = (k >= 2) ? (0.45f + 1.15f * params.brightness) : 1.0f;
        const float velBright = (k >= 3) ? (0.55f + 0.65f * velocity) : 1.0f;
        // A partial that is turned right down is struck all the same, far below hearing, so that it can be turned up while it rings
        partials[k].amp = std::max(kSilent, baseAmps[k] * sculptGain * brightTilt * velBright);
        partials[k].enabled = true;

        const float warbleBeatHz = params.warbleDepth * params.warbleRate * (0.35f + 0.25f * static_cast<float>(k % 4));
        const float freqL = freqHz - warbleBeatHz * 0.5f;
        const float freqR = freqHz + warbleBeatHz * 0.5f;

        const double wL = kTwoPi * static_cast<double>(freqL) / sampleRate;
        const double wR = kTwoPi * static_cast<double>(freqR) / sampleRate;
        partials[k].cosL = static_cast<float>(std::cos(wL));
        partials[k].sinL = static_cast<float>(std::sin(wL));
        partials[k].cosR = static_cast<float>(std::cos(wR));
        partials[k].sinR = static_cast<float>(std::sin(wR));

        const float ratioDamp = std::pow(std::max(1.0f, ratio), 0.25f + params.hfDamp * 1.15f);
        const float partialDecaySec = std::max(params.ringLimit > 0.0f ? 0.02f : 0.06f, params.modalDecay / ratioDamp);
        partials[k].decayStep = static_cast<float>(std::exp(-4.6 / (static_cast<double>(partialDecaySec) * sampleRate)));

        // Fast-decaying bell-metal transient sparkle (20-55 ms) on upper modes for unified crisp articulation
        const double sparkSec = std::max(0.012, 0.055 / std::pow(std::max(1.0f, ratio), 0.55f));
        partials[k].sparkDecay = static_cast<float>(std::exp(-4.6 / (sparkSec * sampleRate)));
    }

    // Per-voice modal energy normalization so dense-partial presets (e.g. Dark Temple Gong)
    // keep clean headroom matching Handbell
    float energySq = 0.0f;
    for (int k = 0; k < kNumPartials; ++k)
    {
        if (partials[k].enabled)
            energySq += partials[k].amp * partials[k].amp;
    }
    const float normScale = 1.0f / std::max(1.0f, std::sqrt(energySq) * 0.85f);
    if (normScale < 1.0f)
    {
        for (int k = 0; k < kNumPartials; ++k)
        {
            if (partials[k].enabled)
                partials[k].amp *= normScale;
        }
    }

    // What rings already follows its new level, within a hundredth of a second
    for (int k = 0; ringing && k < kNumPartials; ++k)
        if (partials[k].enabled && before[k] > 0.0f)
            partials[k].owed += std::log(partials[k].amp / before[k]);

    cachedLevels = params.partials;
    cachedHum = params.humLevel;
    cachedBrightness = params.brightness;
    cachedMaterial = params.materialPreset;
    cachedBellSet = params.bellSet;
    cachedInharm = params.inharmonicity;
    cachedTierce = params.tierceTune;
    cachedWarbleDepth = params.warbleDepth;
    cachedWarbleRate = params.warbleRate;
    cachedModalDecay = params.modalDecay;
    cachedHfDamp = params.hfDamp;
    cachedPitchBend = pitchBendSemis;
}

void ModalBellVoice::exciteModal(float velocity, const ParamSnapshot& params, bool isInitial) noexcept
{
    const float v = std::clamp(velocity, 0.05f, 1.0f);
    const auto clapper = static_cast<ClapperType>(params.clapperType);

    // Short and bright for metal and glass, long and warm for felt and the bow
    const auto& striker = getStrikerSpec(params.clapperType);
    const float baseContactMs = clapper == ClapperType::BowedSwell ? std::max(35.0f, params.attackMs * 0.65f) : striker.contactMs;
    const float impact = getImpactGain(params.clapperLevel);
    const float velTighten = 1.12f - 0.24f * v;
    const float extraAttack = (clapper != ClapperType::BowedSwell && params.attackMs > 4.0f)
        ? (params.attackMs - 4.0f) * 0.45f
        : 0.0f;
    const float randDurationScale = 0.88f + 0.24f * nextUnitRand();
    const float contactMs = std::clamp((baseContactMs * velTighten + extraAttack) * randDurationScale * params.contactScale, 0.25f, 220.0f);

    const double contactSamples = std::max(8.0, static_cast<double>(contactMs) * 0.001 * sampleRate);
    contactProgress = 0.0;
    contactStep = 1.0 / contactSamples;

    const float strikeAngle = nextUnitRand() * static_cast<float>(kTwoPi);
    const bool backStroke = (!isInitial) && ((strikeCounter % 2) == 1);
    const float strokeWarmth = backStroke ? 0.93f : 1.03f;

    // A hard striker moves the weight to the upper partials without making the whole bell louder
    std::array<float, kNumPartials> weights {};
    float plain = 1.0e-9f, weighted = 1.0e-9f;
    for (int k = 0; k < kNumPartials; ++k)
    {
        const auto& p = partials[k];
        if (!p.enabled)
            continue;
        weights[k] = std::exp(-std::max(0.0f, p.ratio - 1.0f) * striker.rolloff)
                     * (p.ratio > 1.0f ? std::pow(p.ratio, striker.lift) : p.ratio < 0.75f ? striker.humShare : 0.5f + 0.5f * striker.humShare);
        plain += p.amp * p.amp;
        weighted += p.amp * p.amp * weights[k] * weights[k];
    }
    const float even = std::min(1.0f, 1.05f * std::sqrt(plain / weighted));

    for (int k = 0; k < kNumPartials; ++k)
    {
        const auto& p = partials[k];
        if (!p.enabled)
        {
            partialInjectL[k] = 0.0f;
            partialInjectR[k] = 0.0f;
            sparkInjectL[k] = 0.0f;
            sparkInjectR[k] = 0.0f;
            continue;
        }

        const float rimMod = 1.0f + 0.16f * std::sin(static_cast<float>(k) * 1.73f + strikeAngle)
                                  + (nextUnitRand() * 2.0f - 1.0f) * 0.07f;
        const float stereoTiltL = 0.94f + 0.12f * nextUnitRand();
        const float stereoTiltR = 0.94f + 0.12f * nextUnitRand();
        const float baseInj = p.amp * v * 0.23f * weights[k] * even * std::clamp(rimMod, 0.74f, 1.26f) * (k >= 2 ? strokeWarmth : 1.0f);

        partialInjectL[k] = baseInj * stereoTiltL;
        partialInjectR[k] = baseInj * stereoTiltR;
        partialSign[k] = (nextUnitRand() < 0.5f) ? 1.0f : -1.0f;

        // Unified bell-metal transient sparkle directly on upper modal partials (k >= 2)
        if (k >= 2 && striker.spark > 0.01f && impact > 0.01f)
        {
            const float shine = baseInj + v * 0.23f * striker.flatness * impact;
            const float sp = shine * striker.spark * impact * (0.45f + 0.55f * v) * 0.95f;
            sparkInjectL[k] = sp * stereoTiltL;
            sparkInjectR[k] = sp * stereoTiltR;
        }
        else
        {
            sparkInjectL[k] = 0.0f;
            sparkInjectR[k] = 0.0f;
        }
    }

    // Only apply slow attackEnv for bowed swells or explicit long attackMs (> 4ms);
    // normal percussive strikes use a crisp 0.35ms anti-click envelope so attacks are immediate!
    const float effectiveAttMs = (clapper == ClapperType::BowedSwell)
        ? std::max(30.0f, params.attackMs)
        : (params.attackMs > 4.0f ? params.attackMs : 0.35f);
    attackRate = static_cast<float>(1.0 / (static_cast<double>(effectiveAttMs) * 0.001 * sampleRate));
    if (isInitial)
        attackEnv = 0.0f;

    pitchDroopEnv = params.pitchDrop * (0.5f + 0.5f * v) * (0.88f + 0.24f * nextUnitRand());
    pitchDroopCoeff = static_cast<float>(std::exp(-1.0 / (0.095 * sampleRate)));
}

void ModalBellVoice::pushKnock(const StrikerSpec& striker, float level) noexcept
{
    // Small bells have small clappers
    const double size = std::clamp(std::pow(static_cast<double>(baseFreqHz) / 523.25, 0.18), 0.75, 1.4);
    const float over = std::max(3.0f, striker.contactMs * 0.35f * 0.001f * static_cast<float>(sampleRate));
    for (int i = 0; i < StrikerSpec::kKnocks; ++i)
    {
        const auto at = static_cast<size_t>(i);
        knock.setTone(i, striker.hertz[at] * size * (0.97 + 0.06 * static_cast<double>(nextUnitRand())), striker.seconds[at], sampleRate);
        knock.push(i, level * striker.levels[at] * (0.85f + 0.30f * nextUnitRand()), over);
    }
}

void ModalBellVoice::triggerExciter(float velocity, const ParamSnapshot& params, bool isInitial) noexcept
{
    const auto clapper = static_cast<ClapperType>(params.clapperType);
    const auto& striker = getStrikerSpec(params.clapperType);
    const float v = std::clamp(velocity, 0.05f, 1.0f);
    const bool backStroke = (!isInitial) && ((strikeCounter % 2) == 1);

    bowActive = false;
    bouncesLeft = 0;
    if (clapper == ClapperType::BowedSwell)
    {
        if (params.clapperLevel > 0.001f)
        {
            bowActive = true;
            bowTime = 0.0f;
            bowTau = std::max(0.045f, params.attackMs * 0.0007f);
            bowGain = params.clapperLevel * v * 0.045f;
            const float bowHz = std::clamp(baseFreqHz * 2.0f, 220.0f, 3600.0f);
            bowBandF = 2.0f * std::sin(static_cast<float>(kPi * std::min<double>(bowHz, sampleRate * 0.42) / sampleRate));
            bowBandQ = 0.25f;
        }
    }
    else if (params.clapperLevel > 0.001f)
    {
        const float impact = getImpactGain(params.clapperLevel);
        const float stroke = (isInitial ? 1.0f : 0.8f) * (backStroke ? 0.88f : 1.0f);
        const float level = impact * v * (0.4f + 0.6f * v) * 0.085f * stroke;
        pushKnock(striker, level);
        if (striker.bounce > 0.0f)
        {
            bouncesLeft = 2;
            bounceGap = samplesToBounce = static_cast<int>(striker.bounceMs * (0.9f + 0.2f * nextUnitRand()) * 0.001f * static_cast<float>(sampleRate));
            bounceLevel = level * striker.bounce;
        }
    }

    // Pitch-locked Harmonic Shimmer (replaces unrelated 4-9 kHz random jingle beeps!)
    // Excite 3 harmonic/sympathetic shimmer modes tied directly to the bell's own pitch
    if (params.jingleAmount > 0.005f)
    {
        static constexpr std::array<float, kNumShimmerModes> shimmerRatios { 2.0f, 4.07f, 5.43f };
        const float sAmt = params.jingleAmount * v * (isInitial ? 0.85f : 1.0f);
        const float nyq = static_cast<float>(sampleRate * 0.43);

        for (int m = 0; m < kNumShimmerModes; ++m)
        {
            auto& sm = shimmerModes[m];
            const float detuneCents = (nextUnitRand() * 2.0f - 1.0f) * 9.0f;
            const float detuneMul = std::pow(2.0f, detuneCents / 1200.0f);
            float sFreq = baseFreqHz * shimmerRatios[m] * detuneMul;
            while (sFreq > nyq && sFreq > 200.0f)
                sFreq *= 0.5f; // fold down an octave cleanly if high note approaches Nyquist

            const double w = kTwoPi * static_cast<double>(sFreq) / sampleRate;
            sm.cosW = static_cast<float>(std::cos(w));
            sm.sinW = static_cast<float>(std::sin(w));
            const double decaySec = 0.045 + 0.065 * nextUnitRand();
            sm.decayStep = static_cast<float>(std::exp(-4.6 / (decaySec * sampleRate)));
            sm.attackStep = static_cast<float>(1.0 / (0.0035 * sampleRate));
            sm.attackEnv = 0.0f;
            sm.targetAmp = sAmt * (0.022f / (1.0f + 0.45f * static_cast<float>(m)));
            sm.delaySamples = static_cast<int>(sampleRate * (0.001 + 0.008 * nextUnitRand()));
            sm.active = true;
            if (isInitial)
            {
                sm.re = 0.0f;
                sm.im = 0.0f;
            }
        }
    }
}

void ModalBellVoice::triggerStrike(float velocity, const SampleBank& bank, const ParamSnapshot& params, bool isInitial) noexcept
{
    currentVelocity = std::clamp(velocity, 0.05f, 1.0f);
    ++strikeCounter;
    const bool backStroke = (!isInitial) && ((strikeCounter % 2) == 1);
    strikePanJitter = (nextUnitRand() * 2.0f - 1.0f) * 0.035f;

    // 1) Sample Layer: crisp immediate natural attack + subtle organic strike-to-strike drift
    if (params.sampleMix > 0.005f)
    {
        // From the note's real pitch, so that the sample stays in tune with the partials in every temperament
        const float effectiveMidi = 69.0f + 12.0f * std::log2(baseFreqHz / 440.0f) + params.samplePitchOffset;
        const int shiftedMidi = std::clamp(static_cast<int>(std::round(effectiveMidi)), 12, 120);
        const auto ref = bank.getSamplePair(params.sampleBank, shiftedMidi);
        if (ref.softData != nullptr && ref.hardData != nullptr && ref.numSamples > 2)
        {
            const int prevSlot = 1 - nextSampleSlot;
            if (sampleSlots[prevSlot].playing)
                sampleSlots[prevSlot].fadeOut = 1.0f;

            auto& slot = sampleSlots[nextSampleSlot];
            nextSampleSlot = prevSlot;

            const float humanScale = 0.55f + 0.75f * params.shakeHumanize;
            const float microCents = (nextUnitRand() * 2.0f - 1.0f) * 3.0f * humanScale;
            const double targetFreq = 440.0 * std::pow(2.0, (static_cast<double>(effectiveMidi) + static_cast<double>(microCents) * 0.01 - 69.0) / 12.0);
            const double baseRootFreq = 440.0 * std::pow(2.0, (ref.baseMidi - 69.0) / 12.0);
            const double pitchRatio = targetFreq / baseRootFreq;

            const float hardnessBias = (params.strikeHardness - 0.5f) * 0.7f;
            const float layerDrift = (nextUnitRand() * 2.0f - 1.0f) * 0.10f * humanScale + (backStroke ? -0.06f : 0.03f);
            const float mix = std::clamp((currentVelocity - 0.25f + hardnessBias + layerDrift) / 0.65f, 0.0f, 1.0f);

            // Crisp 0.2ms anti-click onset by default so original WAV bite is 100% preserved!
            const auto clapper = static_cast<ClapperType>(params.clapperType);
            float sampleAttackMs = 0.20f;
            if (clapper == ClapperType::SoftFelt)
                sampleAttackMs = 3.8f;
            else if (clapper == ClapperType::BowedSwell)
                sampleAttackMs = std::max(28.0f, params.attackMs * 0.8f);
            else if (params.attackMs > 5.0f)
                sampleAttackMs = params.attackMs * 0.5f;

            slot.playing = true;
            slot.position = 0.0;
            slot.rate = pitchRatio * (ref.sampleRate / sampleRate);
            slot.gain = currentVelocity * (isInitial ? 0.94f : 0.80f) * (0.95f + 0.10f * nextUnitRand());
            slot.softGain = std::sqrt(1.0f - mix);
            slot.hardGain = std::sqrt(mix);
            slot.env = 1.0f;
            slot.attackEnv = 0.0f;
            slot.attackStep = static_cast<float>(1.0 / (static_cast<double>(sampleAttackMs) * 0.001 * sampleRate));
            slot.fadeOut = 0.0f;
            slot.softData = ref.softData;
            slot.hardData = ref.hardData;
            slot.numSamples = ref.numSamples;
        }
    }

    // 2) Modal Layer
    exciteModal(currentVelocity, params, isInitial);

    // 3) Clapper & Pitch-Locked Shimmer
    triggerExciter(currentVelocity, params, isInitial);

    // How the striker sounds in the recordings: the usual brass ball leaves them as they are
    {
        const auto& striker = getStrikerSpec(params.clapperType);
        auto gain = [](float decibels) { return std::exp(decibels * 0.11512925f); };
        const float onset = params.clapperLevel >= 0.35f ? striker.recordingOnset * (params.clapperLevel - 0.35f) / 0.65f
                                                         : -7.0f * (0.35f - params.clapperLevel) / 0.35f;
        shelfGain = gain(striker.recordingShelf);
        onsetGain = shelfGain * (gain(static_cast<ClapperType>(params.clapperType) == ClapperType::BowedSwell ? 0.0f : onset) - 1.0f);
        onsetDecay = static_cast<float>(std::exp(-1.0 / (0.011 * sampleRate)));
    }

    // 4) The padded table under a martellato: foam and wood, three low tones and no noise
    if (params.tableThump > 0.0f)
    {
        static constexpr std::array<float, 3> hertz { 88.0f, 151.0f, 243.0f }, seconds { 0.060f, 0.040f, 0.024f }, levels { 0.17f, 0.10f, 0.05f };
        for (int i = 0; i < 3; ++i)
        {
            const auto at = static_cast<size_t>(i);
            table.setTone(i, hertz[at] * (0.94 + 0.12 * static_cast<double>(nextUnitRand())), seconds[at], sampleRate);
            table.push(i, params.tableThump * currentVelocity * levels[at], 0.005f * static_cast<float>(sampleRate));
        }
    }

    // 5) The first touch of an echo comes half a beat after the strike
    if (params.echoes)
    {
        samplesToTouch = -1.0;
        echoLevel = 1.0f;
        touchSamples = 0;
    }
}

void ModalBellVoice::stopNote(bool sustainPedalDown) noexcept
{
    shaker.noteOff(sustainPedalDown);
}

void ModalBellVoice::setSustain(bool down) noexcept
{
    shaker.setSustain(down);
}

bool ModalBellVoice::renderNextBlock(float* outL, float* outR, int numSamples,
                                     const SampleBank& bank, const ParamSnapshot& hostParams, double hostBpm,
                                     uint32_t& outStrikeIncrements, float& outLastStrikeVel,
                                     float& outShakeEnergy, bool& outHeld, StrokeLog& log, int logOffset) noexcept
{
    if (!active)
        return false;

    const ParamSnapshot params = shape(hostParams);
    const double bend = std::exp2(static_cast<double>(pitchBendSemis) / 12.0);

    if (cachedBellSet != params.bellSet ||
        cachedMaterial != params.materialPreset ||
        std::abs(cachedInharm - params.inharmonicity) > 0.002f ||
        std::abs(cachedTierce - params.tierceTune) > 0.005f ||
        std::abs(cachedWarbleDepth - params.warbleDepth) > 0.005f ||
        std::abs(cachedWarbleRate - params.warbleRate) > 0.01f ||
        std::abs(cachedModalDecay - params.modalDecay) > 0.02f ||
        std::abs(cachedHfDamp - params.hfDamp) > 0.005f ||
        std::abs(cachedPitchBend - pitchBendSemis) > 0.002f ||
        !juce::exactlyEqual(cachedHum, params.humLevel) || !juce::exactlyEqual(cachedBrightness, params.brightness) || cachedLevels != params.partials)
    {
        setupPartials(params, firstVelocity, true);
    }

    // Partials on their way to a new level
    std::array<float, kNumPartials> follow;
    follow.fill(1.0f);
    for (int k = 0; k < kNumPartials; ++k)
    {
        auto& p = partials[k];
        if (juce::exactlyEqual(p.owed, 0.0f))
            continue;
        const float most = static_cast<float>(numSamples) / (0.010f * static_cast<float>(sampleRate)) * 3.0f;
        const float now = std::abs(p.owed) < 0.001f ? p.owed : std::clamp(p.owed, -most, most);
        p.owed -= now;
        follow[k] = std::exp(now / static_cast<float>(numSamples));
    }

    const float velMod = 1.0f + params.filterVel * currentVelocity * 1.4f;
    const float cutoff = std::clamp(params.filterCutoff * velMod, 80.0f, static_cast<float>(sampleRate * 0.45));
    const float resQ = 0.65f + params.filterRes * 5.0f;
    svfFilter.setCutoffFrequency(cutoff);
    svfFilter.setResonance(resQ);
    switch (static_cast<FilterMode>(params.filterMode))
    {
        case FilterMode::Lowpass:  svfFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass); break;
        case FilterMode::Bandpass: svfFilter.setType(juce::dsp::StateVariableTPTFilterType::bandpass); break;
        case FilterMode::Highpass: svfFilter.setType(juce::dsp::StateVariableTPTFilterType::highpass); break;
        default:                   svfFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass); break;
    }

    const float sampleDecayCoeff = static_cast<float>(std::exp(-4.6 / (static_cast<double>(std::max(0.1f, params.sampleDecay)) * sampleRate)));
    const float slotFadeStep = static_cast<float>(1.0 / (0.022 * sampleRate));
    const float sampleWeight = params.sampleMix;
    const float modalWeight  = 1.0f - params.sampleMix * 0.72f;

    const bool noteIsReleased = !shaker.isNoteHeldOrSustained();
    const float dampTimeSec = 0.035f + (1.0f - params.handDamp) * 0.24f;
    const float handDampStep = (noteIsReleased && params.handDamp > 0.02f)
        ? static_cast<float>(std::exp(-3.5 / (static_cast<double>(dampTimeSec) * sampleRate)))
        : 1.0f;

    float blockPeak = 0.0f;
    // The tilt turns around the cutoff; a hard strike leans it to the bright side, a soft one to the dark
    const bool tilts = static_cast<FilterMode>(params.filterMode) == FilterMode::Tilt;
    const float tiltDb = getTiltDecibels(params.filterTilt, params.filterVel, currentVelocity);
    const float tiltUp = std::exp(tiltDb * 0.11512925f), tiltDown = 1.0f / tiltUp;
    // One straight line in decibels: (s * up + w) / (s + w * up), which is 0 dB at the cutoff
    const float tiltG = std::tan(static_cast<float>(kPi) * std::min(0.45f, params.filterCutoff * tiltUp / static_cast<float>(sampleRate)));
    const float tiltCoeff = tiltG / (1.0f + tiltG);
    const float shelfCoeff = 1.0f - static_cast<float>(std::exp(-kTwoPi * 2000.0 / sampleRate));
    const float dtSec = static_cast<float>(1.0 / sampleRate);
    const float echoSmoothing = 1.0f - static_cast<float>(std::exp(-1.0 / (0.006 * sampleRate)));

    // Coupled Doppler Vibrato + Tremolo parameters
    const float dopplerAmt = std::clamp(params.dopplerAmount, 0.0f, 1.0f);
    const float dMix = std::clamp(params.dopplerMix, -1.0f, 1.0f); // -1 vib, 0 coupled, +1 trem
    const float vibWeight  = (dMix <= 0.0f) ? (1.0f - 0.4f * dMix) : (1.0f - dMix);
    const float tremWeight = (dMix >= 0.0f) ? (1.0f + 0.4f * dMix) : (1.0f + dMix);
    const float baseDopplerDelay = static_cast<float>(0.0022 * sampleRate);
    const float maxDopplerSwing  = static_cast<float>(0.00055 * sampleRate) * dopplerAmt * vibWeight;

    for (int i = 0; i < numSamples; ++i)
    {
        // 1) Advance Shaking Engine
        const auto shakeStep = shaker.processSample(params, hostBpm);
        if (shakeStep.struck)
        {
            triggerStrike(shakeStep.strikeVelocity, bank, params, false);
            ++outStrikeIncrements;
            log.strike(logOffset + i, midiNote, shakeStep.strikeVelocity);
            outLastStrikeVel = shakeStep.strikeVelocity;
        }
        currentPanSwing = shakeStep.panSwing;
        outShakeEnergy = std::max(outShakeEnergy, shakeStep.visualShakeEnergy);

        // 2) Sample Playback (crisp unmuffled onset + 2-slot crossfade)
        float sampleOut = 0.0f;
        if (sampleWeight > 0.001f)
        {
            for (auto& slot : sampleSlots)
            {
                if (!slot.playing) continue;
                const float sSoft = SampleBank::readCubic(slot.softData, slot.numSamples, slot.position);
                const float sHard = SampleBank::readCubic(slot.hardData, slot.numSamples, slot.position);
                float val = (sSoft * slot.softGain + sHard * slot.hardGain) * slot.gain * slot.env;

                if (slot.attackEnv < 1.0f)
                {
                    slot.attackEnv = std::min(1.0f, slot.attackEnv + slot.attackStep);
                    const float smoothAtt = 0.5f - 0.5f * std::cos(static_cast<float>(kPi) * slot.attackEnv);
                    val *= smoothAtt;
                }

                if (slot.fadeOut > 0.0f)
                {
                    const float fadeGain = 0.5f - 0.5f * std::cos(static_cast<float>(kPi) * slot.fadeOut);
                    val *= fadeGain;
                    slot.fadeOut -= slotFadeStep;
                    if (slot.fadeOut <= 0.0f)
                    {
                        slot.playing = false;
                        continue;
                    }
                }

                sampleOut += val;
                slot.position += slot.rate * bend;
                slot.env *= sampleDecayCoeff;
                if (slot.position >= static_cast<double>(slot.numSamples - 2) || slot.env < 0.00015f)
                    slot.playing = false;
            }
            shelfLow += shelfCoeff * (sampleOut - shelfLow);
            onsetGain *= onsetDecay;
            sampleOut += (sampleOut - shelfLow) * (shelfGain - 1.0f + onsetGain);
        }

        // 3) 12-Partial Stereo Modal Resonators + Crisp Metallic Sparkle
        float modalL = 0.0f;
        float modalR = 0.0f;
        if (modalWeight > 0.001f)
        {
            attackEnv = std::min(1.0f, attackEnv + attackRate);
            const float smoothAttack = 0.5f - 0.5f * std::cos(static_cast<float>(kPi) * attackEnv);

            pitchDroopEnv *= pitchDroopCoeff;
            const float droopScale = (std::abs(pitchDroopEnv) > 0.05f)
                ? std::clamp(pitchDroopEnv * 0.00057762f, -0.04f, 0.04f)
                : 0.0f;

            float pulseWeight = 0.0f;
            if (contactProgress < 1.0)
            {
                const double u = std::min(1.0, contactProgress + 0.5 * contactStep);
                pulseWeight = static_cast<float>(2.0 * (0.5 - 0.5 * std::cos(kTwoPi * u)) * contactStep);
                contactProgress += contactStep;
            }

            for (int k = 0; k < kNumPartials; ++k)
            {
                auto& p = partials[k];
                if (!p.enabled) continue;

                const float step = p.decayStep * follow[k];
                float nReL = (p.reL * p.cosL - p.imL * p.sinL) * step;
                float nImL = (p.reL * p.sinL + p.imL * p.cosL) * step;
                float nReR = (p.reR * p.cosR - p.imR * p.sinR) * step;
                float nImR = (p.reR * p.sinR + p.imR * p.cosR) * step;

                float sReL = (p.sparkReL * p.cosL - p.sparkImL * p.sinL) * p.sparkDecay;
                float sImL = (p.sparkReL * p.sinL + p.sparkImL * p.cosL) * p.sparkDecay;
                float sReR = (p.sparkReR * p.cosR - p.sparkImR * p.sinR) * p.sparkDecay;
                float sImR = (p.sparkReR * p.sinR + p.sparkImR * p.cosR) * p.sparkDecay;

                if (droopScale != 0.0f)
                {
                    const float dL = p.sinL * droopScale;
                    const float dR = p.sinR * droopScale;
                    const float tReL = nReL - nImL * dL;
                    const float tImL = nImL + nReL * dL;
                    const float tReR = nReR - nImR * dR;
                    const float tImR = nImR + nReR * dR;
                    nReL = tReL; nImL = tImL;
                    nReR = tReR; nImR = tImR;
                }

                if (pulseWeight > 0.0f)
                {
                    const float deltaL = partialInjectL[k] * pulseWeight;
                    const float deltaR = partialInjectR[k] * pulseWeight;

                    const float magL = std::hypot(nReL, nImL);
                    if (magL > 1e-4f)
                    {
                        const float invL = 1.0f / magL;
                        const float capped = std::min(deltaL, std::max(0.0f, partialInjectL[k] * 1.45f - magL * 0.25f));
                        nReL += (nReL * invL) * capped;
                        nImL += (nImL * invL) * capped;
                    }
                    else
                    {
                        nImL += deltaL * partialSign[k];
                    }

                    const float magR = std::hypot(nReR, nImR);
                    if (magR > 1e-4f)
                    {
                        const float invR = 1.0f / magR;
                        const float capped = std::min(deltaR, std::max(0.0f, partialInjectR[k] * 1.45f - magR * 0.25f));
                        nReR += (nReR * invR) * capped;
                        nImR += (nImR * invR) * capped;
                    }
                    else
                    {
                        nImR += deltaR * partialSign[k];
                    }

                    // Unified bell-metal upper-partial strike sparkle
                    if (sparkInjectL[k] > 0.0f)
                    {
                        sImL += sparkInjectL[k] * pulseWeight * partialSign[k];
                        sImR += sparkInjectR[k] * pulseWeight * partialSign[k];
                    }
                }

                p.reL = nReL; p.imL = nImL;
                p.reR = nReR; p.imR = nImR;
                p.sparkReL = sReL; p.sparkImL = sImL;
                p.sparkReR = sReR; p.sparkImR = sImR;

                modalL += nReL + sReL;
                modalR += nReR + sReR;
            }

            modalL *= smoothAttack;
            modalR *= smoothAttack;
        }

        // 4) Integrated Clapper Body + Pitch-Locked Harmonic Shimmer
        float exciterMono = 0.0f;
        if (bowActive)
        {
            bowTime += dtSec;
            const float x = bowTime / std::max(0.0002f, bowTau);
            const float white = nextUnitRand() * 2.0f - 1.0f;
            const float v3 = white * x * std::exp(1.0f - x) - bowIc2;
            const float v1 = (bowBandF * bowIc1 + bowBandF * v3) / (1.0f + bowBandF * (bowBandF + bowBandQ));
            const float v2 = bowIc2 + bowBandF * v1;
            bowIc1 = 2.0f * v1 - bowIc1;
            bowIc2 = 2.0f * v2 - bowIc2;
            exciterMono += v1 * bowGain * attackEnv;
            if (x > 9.0f) bowActive = false;
        }
        if (bouncesLeft > 0 && --samplesToBounce <= 0)
        {
            pushKnock(getStrikerSpec(params.clapperType), bounceLevel);
            bounceLevel *= 0.5f;
            samplesToBounce = bounceGap = bounceGap * 6 / 10;
            --bouncesLeft;
        }
        if (knock.isActive())
            exciterMono += knock.process();

        for (int m = 0; m < kNumShimmerModes; ++m)
        {
            auto& sm = shimmerModes[m];
            if (!sm.active) continue;
            if (sm.delaySamples > 0)
            {
                --sm.delaySamples;
                if (sm.delaySamples == 0)
                    sm.im += sm.targetAmp;
                continue;
            }
            const float nRe = (sm.re * sm.cosW - sm.im * sm.sinW) * sm.decayStep;
            const float nIm = (sm.re * sm.sinW + sm.im * sm.cosW) * sm.decayStep;
            sm.re = nRe;
            sm.im = nIm;
            sm.attackEnv = std::min(1.0f, sm.attackEnv + sm.attackStep);
            exciterMono += nRe * sm.attackEnv;
            if (std::hypot(nRe, nIm) < 1e-5f)
                sm.active = false;
        }

        if (table.isActive())
            exciterMono += table.process();

        // Blend Sample + Modal + Exciter
        float sigL = sampleOut * sampleWeight + modalL * modalWeight + exciterMono;
        float sigR = sampleOut * sampleWeight + modalR * modalWeight + exciterMono;

        // 5) Coupled Swinging-Bell Doppler Effect (Vibrato + Distance Tremolo + Air Warmth)
        dopplerBufL[dopplerWrite] = sigL;
        dopplerBufR[dopplerWrite] = sigR;

        if (dopplerAmt > 0.002f)
        {
            const float effRate = params.dopplerRate * (1.0f + 0.45f * std::min(1.0f, shakeStep.visualShakeEnergy));
            dopplerPhase += static_cast<float>(kTwoPi * static_cast<double>(effRate) / sampleRate);
            if (dopplerPhase >= static_cast<float>(kTwoPi))
                dopplerPhase -= static_cast<float>(kTwoPi);

            const float disp = std::sin(dopplerPhase); // +1 = furthest, -1 = closest to mic
            const float delaySamp = std::clamp(baseDopplerDelay + maxDopplerSwing * disp, 1.0f, static_cast<float>(kDopplerDelaySize - 4));

            float dL = readCircularLinear(dopplerBufL, dopplerWrite, delaySamp);
            float dR = readCircularLinear(dopplerBufR, dopplerWrite, delaySamp);

            // Distance amplitude tremolo: louder when swinging toward mic (-disp)
            const float tremGain = std::max(0.25f, 1.0f + dopplerAmt * tremWeight * 0.22f * (-disp));
            dL *= tremGain;
            dR *= tremGain;

            // Subtle distance air warmth when bell swings further away (disp > 0)
            const float farAmt = std::max(0.0f, disp) * dopplerAmt * 0.24f;
            dopplerAirLpL += 0.38f * (dL - dopplerAirLpL);
            dopplerAirLpR += 0.38f * (dR - dopplerAirLpR);
            sigL = dL + (dopplerAirLpL - dL) * farAmt;
            sigR = dR + (dopplerAirLpR - dR) * farAmt;
        }

        dopplerWrite = (dopplerWrite + 1) & (kDopplerDelaySize - 1);

        // 6) Filter (Tilt vs SVF)
        if (tilts)
        {
            auto turn = [&](float in, float& state)
            {
                const float step = (in - state) * tiltCoeff, low = state + step;
                state = low + step;
                return in * tiltUp + low * (tiltDown - tiltUp);
            };
            sigL = turn(sigL, tiltLowL);
            sigR = turn(sigR, tiltLowR);
        }
        else if (params.filterCutoff < 19200.0f || params.filterMode != 0 || params.filterRes > 0.12f)
        {
            sigL = svfFilter.processSample(0, sigL);
            sigR = svfFilter.processSample(1, sigR);
        }

        // 7) Soft Brass Saturation
        if (params.saturation > 0.01f)
        {
            const float drive = 1.0f + params.saturation * 4.5f;
            const float satL = std::tanh(sigL * drive) / std::tanh(drive);
            const float satR = std::tanh(sigR * drive) / std::tanh(drive);
            sigL = sigL + (satL - sigL) * params.saturation;
            sigR = sigR + (satR - sigR) * params.saturation;
        }

        if (params.echoes)
        {
            const double touchInterval = 30.0 / std::clamp(hostBpm, 40.0, 300.0) * sampleRate;
            if (samplesToTouch < 0.0)
                samplesToTouch = touchInterval;
            if ((samplesToTouch -= 1.0) <= 0.0)
            {
                samplesToTouch = touchInterval;
                echoLevel *= 0.62f;
                touchSamples = static_cast<int>(0.055 * sampleRate);
            }
            const float target = touchSamples > 0 ? echoLevel * 0.22f : echoLevel;
            touchSamples = std::max(0, touchSamples - 1);
            echoGain += echoSmoothing * (target - echoGain);
            sigL *= echoGain;
            sigR *= echoGain;
        }

        sigL *= params.noteLevel;
        sigR *= params.noteLevel;

        // 8) Hand Damp envelope on release
        if (noteIsReleased && params.handDamp > 0.02f)
        {
            handDampEnv = handDampEnv * handDampStep + (1.0f - params.handDamp) * (1.0f - handDampStep) * 0.25f;
            if (params.handDamp > 0.85f && handDampEnv < 0.001f)
                handDampEnv = 0.0f;
            sigL *= handDampEnv;
            sigR *= handDampEnv;
        }

        // 9) Stereo Width & Table Placement Panning
        const float mid = 0.5f * (sigL + sigR);
        const float side = 0.5f * (sigL - sigR) * params.stereoWidth;
        const float wL = mid + side;
        const float wR = mid - side;

        const float pan = std::clamp((basePan + currentPanSwing + strikePanJitter) * std::min(1.25f, params.stereoWidth), -0.95f, 0.95f);
        const float panAngle = (pan + 1.0f) * 0.25f * static_cast<float>(kTwoPi * 0.5);
        const float gainL = std::cos(panAngle);
        const float gainR = std::sin(panAngle);

        const float finalL = wL * gainL * 1.35f;
        const float finalR = wR * gainR * 1.35f;

        outL[i] += finalL;
        outR[i] += finalR;

        blockPeak = std::max(blockPeak, std::max(std::abs(finalL), std::abs(finalR)));
    }

    outHeld = shaker.isNoteHeldOrSustained();

    const bool anySlotPlaying = sampleSlots[0].playing || sampleSlots[1].playing;
    if (blockPeak < 1e-5f && !anySlotPlaying && !outHeld && contactProgress >= 1.0 && !bowActive && bouncesLeft == 0 && !knock.isActive() && !table.isActive())
    {
        silenceCounter += numSamples;
        if (silenceCounter > static_cast<int>(sampleRate * 0.08))
            active = false;
    }
    else
    {
        silenceCounter = 0;
    }

    return active;
}

} // namespace BellRoom
