#include "RoomReverb.h"

namespace BellRoom
{

namespace
{
    constexpr float kSpeedOfSound = 343.0f;

    struct Vec3
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
    };

    inline float dist3(const Vec3& a, const Vec3& b) noexcept
    {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        const float dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    inline float readLinearWrap(const std::vector<float>& buf, int writeIdx, float delaySamples) noexcept
    {
        const int sz = static_cast<int>(buf.size());
        float readPos = static_cast<float>(writeIdx) - delaySamples;
        while (readPos < 0.0f) readPos += static_cast<float>(sz);
        while (readPos >= static_cast<float>(sz)) readPos -= static_cast<float>(sz);

        const int i0 = static_cast<int>(readPos);
        const int i1 = (i0 + 1) % sz;
        const float frac = readPos - static_cast<float>(i0);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }

    inline float softHeadroom(float x) noexcept
    {
        return 2.8f * std::tanh(x * (1.0f / 2.8f));
    }

    inline float softCeiling(float x) noexcept
    {
        const float a = std::abs(x);
        if (a <= 0.92f)
            return x;
        const float shaped = 0.92f + 0.06f * std::tanh((a - 0.92f) / 0.06f);
        return (x < 0.0f) ? -shaped : shaped;
    }
}

void RoomReverb::prepare(double newSampleRate) noexcept
{
    sampleRate = std::max(8000.0, newSampleRate);
    const double srScale = sampleRate / 48000.0;

    preDelayL.assign(kMaxPreDelaySamples, 0.0f);
    preDelayR.assign(kMaxPreDelaySamples, 0.0f);
    preDelayWrite = 0;

    static constexpr std::array<int, kNumFdn> primeBase48k {
        1187, 1453, 1789, 2111, 2477, 2851, 3253, 3671
    };

    for (int c = 0; c < kNumFdn; ++c)
    {
        fdn[c].baseLen = std::max(64, static_cast<int>(std::round(primeBase48k[c] * srScale)));
        fdn[c].buffer.assign(static_cast<size_t>(std::max(kMaxDelaySamples, fdn[c].baseLen * 2 + 128)), 0.0f);
        fdn[c].writeIdx = 0;
        fdn[c].lpState = 0.0f;
        fdn[c].dcX1 = fdn[c].dcY1 = 0.0f;
        fdn[c].lfoPhase = static_cast<float>(c) * 0.785398f;
    }

    shimmerBufL.assign(kShimmerGrainSize * 2, 0.0f);
    shimmerBufR.assign(kShimmerGrainSize * 2, 0.0f);
    shimmerWrite = 0;
    shimmerPhaseA = 0.0;
    shimmerPhaseB = 0.5;
    shimmerFbL = shimmerFbR = 0.0f;

    sympBufL.assign(4096, 0.0f);
    sympBufR.assign(4096, 0.0f);
    sympWrite = 0;
    sympLpL = sympLpR = 0.0f;

    reset();
}

void RoomReverb::reset() noexcept
{
    std::fill(preDelayL.begin(), preDelayL.end(), 0.0f);
    std::fill(preDelayR.begin(), preDelayR.end(), 0.0f);
    preDelayWrite = 0;

    const float initDirect = static_cast<float>((1.35f / kSpeedOfSound) * sampleRate);
    smoothDirectDelayL = initDirect;
    smoothDirectDelayR = initDirect;
    for (int w = 0; w < kNumWalls; ++w)
    {
        smoothWallDelayL[w] = static_cast<float>((0.017f + 0.008f * static_cast<float>(w)) * sampleRate);
        smoothWallDelayR[w] = smoothWallDelayL[w];
        wallLpL[w] = 0.0f;
        wallLpR[w] = 0.0f;
    }
    airLpL = airLpR = 0.0f;
    proxLpL = proxLpR = 0.0f;
    binauralLpL = binauralLpR = 0.0f;

    for (auto& ch : fdn)
    {
        std::fill(ch.buffer.begin(), ch.buffer.end(), 0.0f);
        ch.writeIdx = 0;
        ch.lpState = 0.0f;
        ch.dcX1 = ch.dcY1 = 0.0f;
    }
    std::fill(shimmerBufL.begin(), shimmerBufL.end(), 0.0f);
    std::fill(shimmerBufR.begin(), shimmerBufR.end(), 0.0f);
    shimmerFbL = shimmerFbR = 0.0f;
    std::fill(sympBufL.begin(), sympBufL.end(), 0.0f);
    std::fill(sympBufR.begin(), sympBufR.end(), 0.0f);
    sympLpL = sympLpR = 0.0f;
    compEnv = 0.0f;
    peakLimEnv = 0.0f;
}

void RoomReverb::processBlock(float* left, float* right, int numSamples, const ParamSnapshot& params,
                              const float* spaceLeft, const float* spaceRight) noexcept
{
    // 1) Virtual Room Geometry (scaled by reverb_size)
    const float roomW = 5.0f + params.reverbSize * 13.0f;  // 5..18 m (x in [-roomW/2, +roomW/2])
    const float roomD = 6.5f + params.reverbSize * 15.5f;  // 6.5..22 m (y in [0, roomD])
    const float roomH = 3.2f + params.reverbSize * 7.8f;   // 3.2..11 m (z in [0, roomH])
    const float halfW = roomW * 0.5f;

    // Bell source center sits near front of room on oak table
    const Vec3 sourcePos { 0.0f, 1.50f, 1.00f };

    // Virtual stereo mic pair placement
    const float micX = std::clamp(params.micPan * (halfW - 0.35f), -halfW + 0.35f, halfW - 0.35f);
    const float micY = std::clamp(sourcePos.y + params.micDistance + params.micFar, 1.65f, roomD - 0.35f);
    const float micZ = std::clamp(params.micHeight, 0.30f, roomH - 0.25f);

    const auto micCfg = static_cast<MicConfig>(params.micConfig);
    float capsuleHalfSpacing = 0.085f; // ORTF 17 cm default
    bool hasProximity = true;
    float sideWidthMul = 1.0f;
    switch (micCfg)
    {
        case MicConfig::XYCoincident: capsuleHalfSpacing = 0.00f; hasProximity = true;  sideWidthMul = 0.85f; break;
        case MicConfig::ORTFStereo:   capsuleHalfSpacing = 0.085f; hasProximity = true;  sideWidthMul = 1.05f; break;
        case MicConfig::SpacedAB:     capsuleHalfSpacing = 0.275f; hasProximity = false; sideWidthMul = 1.25f; break;
        case MicConfig::MidSide:      capsuleHalfSpacing = 0.02f;  hasProximity = true;  sideWidthMul = 1.38f; break;
        case MicConfig::Binaural:     capsuleHalfSpacing = 0.09f;  hasProximity = false; sideWidthMul = 1.15f; break;
        default: break;
    }

    const Vec3 micL { micX - capsuleHalfSpacing, micY, micZ };
    const Vec3 micR { micX + capsuleHalfSpacing, micY, micZ };

    // Direct path distances & ITD delays (with relative offset >= 1 sample to avoid negative delay)
    const float distDirL = std::max(0.18f, dist3(sourcePos, micL));
    const float distDirR = std::max(0.18f, dist3(sourcePos, micR));
    const float minDirectDist = std::min(distDirL, distDirR);
    const float targetDirectDelayL = std::clamp(1.0f + ((distDirL - minDirectDist) / kSpeedOfSound) * static_cast<float>(sampleRate),
                                                1.0f, static_cast<float>(kMaxPreDelaySamples - 256));
    const float targetDirectDelayR = std::clamp(1.0f + ((distDirR - minDirectDist) / kSpeedOfSound) * static_cast<float>(sampleRate),
                                                1.0f, static_cast<float>(kMaxPreDelaySamples - 256));

    // Direct sound level & panning ILD from mic position
    const float avgDist = 0.5f * (distDirL + distDirR);
    const float faintest = 0.38f - 0.24f * std::min(1.0f, params.micFar / 4.0f); // it goes on fading beyond 6 m
    const float distAtten = std::clamp(1.08f / (0.85f + 0.28f * avgDist), faintest, 1.08f);
    // Relative ILD when mic is off-axis left/right
    const float panAngleBias = std::clamp(-micX / std::max(0.6f, avgDist), -0.85f, 0.85f);
    const float directGainL = distAtten * std::clamp(1.0f - 0.38f * panAngleBias, 0.52f, 1.32f);
    const float directGainR = distAtten * std::clamp(1.0f + 0.38f * panAngleBias, 0.52f, 1.32f);

    // Air absorption LP on direct path (20kHz close -> 5.5kHz at 6m)
    const float airCutHz = std::clamp(21000.0f - avgDist * 2600.0f, 5200.0f, 20000.0f);
    const float airCoeff = 1.0f - static_cast<float>(std::exp(-6.2831853 * static_cast<double>(airCutHz) / sampleRate));

    // Proximity bass boost below 240Hz when close (< 0.85m)
    const float proxAmount = (hasProximity && avgDist < 0.90f) ? ((0.90f - avgDist) / 0.70f) * 0.35f : 0.0f;
    const float proxCoeff = 1.0f - static_cast<float>(std::exp(-6.2831853 * 240.0 / sampleRate));

    // Binaural contralateral head-shadow LP when mic is off-center
    const float binShadowCutL = (micCfg == MicConfig::Binaural && panAngleBias > 0.05f) ? (18000.0f - panAngleBias * 12000.0f) : 20000.0f;
    const float binShadowCutR = (micCfg == MicConfig::Binaural && panAngleBias < -0.05f) ? (18000.0f + panAngleBias * 12000.0f) : 20000.0f;
    const float binCoeffL = 1.0f - static_cast<float>(std::exp(-6.2831853 * static_cast<double>(binShadowCutL) / sampleRate));
    const float binCoeffR = 1.0f - static_cast<float>(std::exp(-6.2831853 * static_cast<double>(binShadowCutR) / sampleRate));

    // 2) 6-Wall 1st-Order Image-Source Early Reflections
    const std::array<Vec3, kNumWalls> imageSources {{
        { -roomW - sourcePos.x, sourcePos.y, sourcePos.z }, // Left wall (-halfW)
        {  roomW - sourcePos.x, sourcePos.y, sourcePos.z }, // Right wall (+halfW)
        { sourcePos.x, -sourcePos.y, sourcePos.z },         // Front wall (y = 0)
        { sourcePos.x, 2.0f * roomD - sourcePos.y, sourcePos.z }, // Back wall (y = roomD)
        { sourcePos.x, sourcePos.y, -sourcePos.z },         // Floor (z = 0)
        { sourcePos.x, sourcePos.y, 2.0f * roomH - sourcePos.z }  // Ceiling (z = roomH)
    }};

    // Room surface acoustic absorption
    float wallReflectGain = 0.78f;
    float wallAbsorbHz = 4800.0f;
    float surfaceDecayMul = 1.0f;
    switch (static_cast<RoomSurface>(params.roomSurface))
    {
        case RoomSurface::WoodParlor:   wallReflectGain = 0.76f; wallAbsorbHz = 4800.0f;  surfaceDecayMul = 1.00f; break;
        case RoomSurface::StoneChapel:  wallReflectGain = 1.04f; wallAbsorbHz = 11500.0f; surfaceDecayMul = 1.25f; break;
        case RoomSurface::ConcertHall:  wallReflectGain = 0.90f; wallAbsorbHz = 7200.0f;  surfaceDecayMul = 1.12f; break;
        case RoomSurface::VelvetStudio: wallReflectGain = 0.44f; wallAbsorbHz = 2600.0f;  surfaceDecayMul = 0.68f; break;
        default: break;
    }
    const float wallLpCoeff = 1.0f - static_cast<float>(std::exp(-6.2831853 * static_cast<double>(wallAbsorbHz) / sampleRate));

    std::array<float, kNumWalls> targetWallDelayL {}, targetWallDelayR {};
    std::array<float, kNumWalls> wallGainL {}, wallGainR {};
    for (int w = 0; w < kNumWalls; ++w)
    {
        const float dL = std::max(0.5f, dist3(imageSources[w], micL));
        const float dR = std::max(0.5f, dist3(imageSources[w], micR));
        const float relDelayL = std::max(2.0f, 1.0f + ((dL - minDirectDist) / kSpeedOfSound) * static_cast<float>(sampleRate));
        const float relDelayR = std::max(2.0f, 1.0f + ((dR - minDirectDist) / kSpeedOfSound) * static_cast<float>(sampleRate));
        targetWallDelayL[w] = std::clamp(relDelayL, 2.0f, static_cast<float>(kMaxPreDelaySamples - 256));
        targetWallDelayR[w] = std::clamp(relDelayR, 2.0f, static_cast<float>(kMaxPreDelaySamples - 256));

        const float floorBoost = (w == 4) ? 0.85f : 1.0f; // table/floor reflection slightly warmer
        wallGainL[w] = (wallReflectGain * floorBoost) / (1.0f + 0.35f * dL);
        wallGainR[w] = (wallReflectGain * floorBoost) / (1.0f + 0.35f * dR);
    }

    // Distance naturally increases room/tail ratio relative to close miking
    const float distanceWetScale = std::clamp(0.68f + 0.22f * avgDist, 0.65f, 1.55f);
    const float wetGain = params.reverbMix * 0.95f * distanceWetScale;
    const float erWetGain = (0.35f + 0.65f * params.reverbMix) * distanceWetScale * 0.55f;

    const float sizeScale = 0.45f + params.reverbSize * 0.95f;
    const float preDelaySamples = std::clamp(params.reverbPredelay * 0.001f * static_cast<float>(sampleRate),
                                             1.0f, static_cast<float>(kMaxPreDelaySamples - 256));

    const float rt60 = std::max(0.25f, params.reverbDecay * surfaceDecayMul);
    const float dampCoeff = 0.12f + (1.0f - params.reverbDamp) * 0.78f;

    std::array<float, kNumFdn> chFeedback {};
    for (int c = 0; c < kNumFdn; ++c)
    {
        const float delaySec = static_cast<float>(fdn[c].baseLen) * sizeScale / static_cast<float>(sampleRate);
        chFeedback[c] = std::clamp(std::pow(0.001f, delaySec / rt60), 0.15f, 0.968f);
    }

    // Master Glue Compressor (-10 dB, 3.5:1, 2.5ms/180ms) + Fast Linked Peak Limiter (0.86, 0.25ms/55ms)
    const float compThresh = 0.3162278f;
    const float compAtt = static_cast<float>(std::exp(-1.0 / (0.0025 * sampleRate)));
    const float compRel = static_cast<float>(std::exp(-1.0 / (0.180 * sampleRate)));
    const float limThresh = 0.86f;
    const float limAtt = static_cast<float>(std::exp(-1.0 / (0.00025 * sampleRate)));
    const float limRel = static_cast<float>(std::exp(-1.0 / (0.055 * sampleRate)));

    const float sympDelayL = static_cast<float>(sampleRate * 0.0113);
    const float sympDelayR = static_cast<float>(sampleRate * 0.0149);
    const float sympAmt = params.sympathy * 0.38f;

    const float lfoInc = static_cast<float>(2.0 * 3.14159265358979323846 * 0.45 / sampleRate);
    const double shimmerStep = 1.0 / static_cast<double>(kShimmerGrainSize);
    const float delaySmoothCoeff = 1.0f - static_cast<float>(std::exp(-1.0 / (0.025 * sampleRate)));

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = left[i];
        float inR = right[i];

        // Sympathetic resonance subtle stereo comb halo
        if (sympAmt > 0.002f)
        {
            const float sL = readLinearWrap(sympBufL, sympWrite, sympDelayL);
            const float sR = readLinearWrap(sympBufR, sympWrite, sympDelayR);
            sympLpL += 0.25f * (sL - sympLpL);
            sympLpR += 0.25f * (sR - sympLpR);
            sympBufL[sympWrite] = softHeadroom(inL + sympLpR * (0.45f * params.sympathy));
            sympBufR[sympWrite] = softHeadroom(inR + sympLpL * (0.45f * params.sympathy));
            sympWrite = (sympWrite + 1) % static_cast<int>(sympBufL.size());
            inL += sympLpL * sympAmt;
            inR += sympLpR * sympAmt;
        }

        preDelayL[preDelayWrite] = inL;
        preDelayR[preDelayWrite] = inR;

        // Smooth direct ITD delays & compute direct mic capture
        smoothDirectDelayL += delaySmoothCoeff * (targetDirectDelayL - smoothDirectDelayL);
        smoothDirectDelayR += delaySmoothCoeff * (targetDirectDelayR - smoothDirectDelayR);

        float dirL = readLinearWrap(preDelayL, preDelayWrite, smoothDirectDelayL) * directGainL;
        float dirR = readLinearWrap(preDelayR, preDelayWrite, smoothDirectDelayR) * directGainR;

        // Air absorption
        airLpL += airCoeff * (dirL - airLpL);
        airLpR += airCoeff * (dirR - airLpR);
        dirL = airLpL;
        dirR = airLpR;

        // Proximity bass warmth when close
        if (proxAmount > 0.001f)
        {
            proxLpL += proxCoeff * (dirL - proxLpL);
            proxLpR += proxCoeff * (dirR - proxLpR);
            dirL += proxLpL * proxAmount;
            dirR += proxLpR * proxAmount;
        }

        // Binaural head-shadow
        if (micCfg == MicConfig::Binaural)
        {
            binauralLpL += binCoeffL * (dirL - binauralLpL);
            binauralLpR += binCoeffR * (dirR - binauralLpR);
            dirL = binauralLpL;
            dirR = binauralLpR;
        }

        // 6-Wall Image-Source Early Reflections
        float earlyL = 0.0f;
        float earlyR = 0.0f;
        for (int w = 0; w < kNumWalls; ++w)
        {
            smoothWallDelayL[w] += delaySmoothCoeff * (targetWallDelayL[w] - smoothWallDelayL[w]);
            smoothWallDelayR[w] += delaySmoothCoeff * (targetWallDelayR[w] - smoothWallDelayR[w]);

            const float rawL = readLinearWrap(preDelayL, preDelayWrite, smoothWallDelayL[w]) * wallGainL[w];
            const float rawR = readLinearWrap(preDelayR, preDelayWrite, smoothWallDelayR[w]) * wallGainR[w];

            // Opposite walls cross-reflect gently into L/R
            const float crossL = (w == 0 || w == 1) ? (rawL * 0.75f + rawR * 0.25f) : rawL;
            const float crossR = (w == 0 || w == 1) ? (rawR * 0.75f + rawL * 0.25f) : rawR;

            wallLpL[w] += wallLpCoeff * (crossL - wallLpL[w]);
            wallLpR[w] += wallLpCoeff * (crossR - wallLpR[w]);

            earlyL += wallLpL[w];
            earlyR += wallLpR[w];
        }

        // Apply mic config stereo width to reflections
        const float erMid = 0.5f * (earlyL + earlyR);
        const float erSide = 0.5f * (earlyL - earlyR) * sideWidthMul;
        earlyL = erMid + erSide;
        earlyR = erMid - erSide;

        // Diffuse FDN Late Reverb + Octave Shimmer
        float lateRevL = 0.0f;
        float lateRevR = 0.0f;
        if (spaceLeft != nullptr)
        {
            // A convolved space takes the place of the room's own tail
            lateRevL = spaceLeft[i];
            lateRevR = spaceRight[i];
        }
        else if (wetGain > 0.001f)
        {
            const float pdL = readLinearWrap(preDelayL, preDelayWrite, preDelaySamples) * 0.75f + earlyL * 0.25f;
            const float pdR = readLinearWrap(preDelayR, preDelayWrite, preDelaySamples) * 0.75f + earlyR * 0.25f;

            std::array<float, kNumFdn> x {};
            for (int c = 0; c < kNumFdn; ++c)
            {
                fdn[c].lfoPhase += lfoInc;
                if (fdn[c].lfoPhase > 6.2831853f) fdn[c].lfoPhase -= 6.2831853f;
                const float mod = std::sin(fdn[c].lfoPhase) * 6.0f;
                const float dSamples = static_cast<float>(fdn[c].baseLen) * sizeScale + mod;
                float raw = readLinearWrap(fdn[c].buffer, fdn[c].writeIdx, std::max(16.0f, dSamples));

                fdn[c].lpState += dampCoeff * (raw - fdn[c].lpState);
                const float dc = fdn[c].lpState - fdn[c].dcX1 + 0.995f * fdn[c].dcY1;
                fdn[c].dcX1 = fdn[c].lpState;
                fdn[c].dcY1 = dc;
                x[c] = dc;
            }

            std::array<float, kNumFdn> h = x;
            for (int step = 1; step < kNumFdn; step <<= 1)
            {
                for (int k = 0; k < kNumFdn; k += step * 2)
                {
                    for (int j = 0; j < step; ++j)
                    {
                        const float a = h[k + j];
                        const float b = h[k + j + step];
                        h[k + j] = a + b;
                        h[k + j + step] = a - b;
                    }
                }
            }
            constexpr float hadamardNorm = 0.35355339f;

            float shimOutL = 0.0f;
            float shimOutR = 0.0f;
            if (params.reverbShimmer > 0.002f)
            {
                const float tankMonoL = (x[0] + x[2] + x[4] + x[6]) * 0.25f;
                const float tankMonoR = (x[1] + x[3] + x[5] + x[7]) * 0.25f;
                const int sSize = static_cast<int>(shimmerBufL.size());
                shimmerBufL[shimmerWrite] = softHeadroom(pdL * 0.35f + tankMonoL * 0.65f);
                shimmerBufR[shimmerWrite] = softHeadroom(pdR * 0.35f + tankMonoR * 0.65f);

                const float delayA = static_cast<float>((1.0 - shimmerPhaseA) * static_cast<double>(kShimmerGrainSize));
                const float delayB = static_cast<float>((1.0 - shimmerPhaseB) * static_cast<double>(kShimmerGrainSize));
                const float winA = static_cast<float>(0.5 - 0.5 * std::cos(6.283185307 * shimmerPhaseA));
                const float winB = static_cast<float>(0.5 - 0.5 * std::cos(6.283185307 * shimmerPhaseB));

                shimOutL = (readLinearWrap(shimmerBufL, shimmerWrite, delayA) * winA
                          + readLinearWrap(shimmerBufL, shimmerWrite, delayB) * winB) * params.reverbShimmer;
                shimOutR = (readLinearWrap(shimmerBufR, shimmerWrite, delayA) * winA
                          + readLinearWrap(shimmerBufR, shimmerWrite, delayB) * winB) * params.reverbShimmer;

                shimmerPhaseA += shimmerStep;
                shimmerPhaseB += shimmerStep;
                if (shimmerPhaseA >= 1.0) shimmerPhaseA -= 1.0;
                if (shimmerPhaseB >= 1.0) shimmerPhaseB -= 1.0;
                shimmerWrite = (shimmerWrite + 1) % sSize;
                shimmerFbL = softHeadroom(shimOutL * 0.65f);
                shimmerFbR = softHeadroom(shimOutR * 0.65f);
            }

            for (int c = 0; c < kNumFdn; ++c)
            {
                const float inj = (c % 2 == 0) ? (pdL * 0.42f + shimmerFbL * 0.36f) : (pdR * 0.42f + shimmerFbR * 0.36f);
                const float nextSample = softHeadroom(inj + h[c] * hadamardNorm * chFeedback[c]);
                fdn[c].buffer[fdn[c].writeIdx] = nextSample;
                fdn[c].writeIdx = (fdn[c].writeIdx + 1) % static_cast<int>(fdn[c].buffer.size());
            }

            const float lateL = (x[0] + x[2] + x[4] + x[6]) * 0.34f;
            const float lateR = (x[1] + x[3] + x[5] + x[7]) * 0.34f;

            lateRevL = lateL + shimOutL * 0.40f;
            lateRevR = lateR + shimOutR * 0.40f;
        }

        preDelayWrite = (preDelayWrite + 1) % kMaxPreDelaySamples;

        float outL = (dirL * 0.88f + earlyL * erWetGain + lateRevL * wetGain) * params.masterGain;
        float outR = (dirR * 0.88f + earlyR * erWetGain + lateRevR * wetGain) * params.masterGain;

        if (params.limiterOn)
        {
            const float peak = std::max(std::abs(outL), std::abs(outR));

            // 1) Gentle glue compressor
            const float coeff = (peak > compEnv) ? compAtt : compRel;
            compEnv = compEnv * coeff + peak * (1.0f - coeff);
            float compGain = 1.0f;
            if (compEnv > compThresh)
            {
                const float over = compEnv / compThresh;
                const float target = compThresh * std::pow(over, 1.0f / 3.5f);
                compGain = target / std::max(compEnv, 1e-6f);
            }
            outL *= compGain;
            outR *= compGain;

            // 2) Fast linked stereo peak limiter
            const float postCompPeak = std::max(std::abs(outL), std::abs(outR));
            const float limCoeff = (postCompPeak > peakLimEnv) ? limAtt : limRel;
            peakLimEnv = peakLimEnv * limCoeff + postCompPeak * (1.0f - limCoeff);
            if (peakLimEnv > limThresh)
            {
                const float limGain = limThresh / peakLimEnv;
                outL *= limGain;
                outR *= limGain;
            }

            // 3) C1-continuous soft safety ceiling (exact value & derivative match at 0.92, bounded < 0.98)
            outL = softCeiling(outL);
            outR = softCeiling(outR);
        }

        left[i] = outL;
        right[i] = outR;
    }
}

} // namespace BellRoom
