#include "ShakingEngine.h"

namespace BellRoom
{

namespace
{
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
}

void ShakingEngine::prepare(double newSampleRate) noexcept
{
    sampleRate = std::max(8000.0, newSampleRate);
    reset();
}

void ShakingEngine::reset() noexcept
{
    noteHeld = false;
    sustained = false;
    baseVelocity = 0.8f;
    polyAT = 0.0f;
    chanAT = 0.0f;
    hasPolyAT = false;
    scheduledRemaining = 0;
    totalBurstShakes = 0;
    burstIndex = 0;
    totalStrikesFired = 0;
    strokeParity = 0;
    samplesUntilNext = 0.0;
    doubleTapSecondPending = false;
    doubleTapIntervalSamples = 0.0;
    wristPhase = 0.0f;
    bellAngle = 0.0f;
    bellVel = 0.0f;
    clapperAngle = 0.0f;
    clapperVel = 0.0f;
    pendulumCooldownSamples = 0;
    pendulumBurstDrive = 0.0f;
    visualEnergy = 0.0f;
}

float ShakingEngine::nextRand() noexcept
{
    rngState = rngState * 1664525u + 1013904223u;
    return static_cast<float>((rngState >> 8) & 0x00FFFFFF) / static_cast<float>(0x01000000);
}

void ShakingEngine::noteOn(float initialVelocity, uint32_t seed) noexcept
{
    rngState = (seed == 0u) ? 0x2468ACE1u : seed;
    noteHeld = true;
    sustained = false;
    baseVelocity = std::clamp(initialVelocity, 0.02f, 1.0f);
    polyAT = 0.0f;
    hasPolyAT = false;
    totalStrikesFired = 1;
    burstIndex = 0;
    strokeParity = 1;
    doubleTapSecondPending = false;
    wristPhase = 0.0f;
    bellAngle = 0.35f * baseVelocity;
    bellVel = 0.0f;
    clapperAngle = 0.0f;
    clapperVel = -1.6f * baseVelocity;
    pendulumCooldownSamples = static_cast<int>(sampleRate * 0.045);
    pendulumBurstDrive = baseVelocity;
    visualEnergy = std::min(1.4f, 0.65f * baseVelocity + 0.25f);
    samplesUntilNext = -1.0; // Flag: initialize interval on first processSample
    scheduledRemaining = -1; // Flag: compute burst count on first processSample
}

void ShakingEngine::noteOff(bool sustainPedalDown) noexcept
{
    noteHeld = false;
    sustained = sustainPedalDown;
}

void ShakingEngine::setSustain(bool down) noexcept
{
    if (!noteHeld)
        sustained = down;
}

void ShakingEngine::setPolyAftertouch(float pressure) noexcept
{
    polyAT = std::clamp(pressure, 0.0f, 1.0f);
    hasPolyAT = true;
}

void ShakingEngine::setChannelAftertouch(float pressure) noexcept
{
    chanAT = std::clamp(pressure, 0.0f, 1.0f);
}

void ShakingEngine::setModWheel(float value) noexcept
{
    modWheel = std::clamp(value, 0.0f, 1.0f);
}

double ShakingEngine::computeBaseIntervalSamples(const ParamSnapshot& params, double hostBpm) const noexcept
{
    double hz = static_cast<double>(params.shakeRate);
    if (params.shakeSync)
    {
        const double bpm = std::clamp(hostBpm, 30.0, 300.0);
        const double beats = static_cast<double>(divisionBeats(params.shakeDiv));
        hz = (bpm / 60.0) / beats;
    }
    hz = std::clamp(hz, 0.5, 45.0);
    return sampleRate / hz;
}

double ShakingEngine::computeEffectiveIntervalSamples(const ParamSnapshot& params, double hostBpm, float controlLevel) noexcept
{
    double interval = computeBaseIntervalSamples(params, hostBpm);
    const auto algo = static_cast<ShakeAlgorithm>(params.shakeAlgo);
    const auto src  = static_cast<ShakeSource>(params.shakeSource);

    // Rate modulation by control level
    if (src == ShakeSource::ModWheel || src == ShakeSource::PolyAftertouch || src == ShakeSource::Hybrid)
    {
        const float rateScale = 0.55f + 1.15f * std::clamp(controlLevel, 0.0f, 1.0f);
        interval /= static_cast<double>(rateScale);
    }

    if (algo == ShakeAlgorithm::Accelerando)
    {
        const float prog = (totalBurstShakes > 0)
            ? std::min(1.0f, static_cast<float>(burstIndex) / static_cast<float>(std::max(1, totalBurstShakes)))
            : std::min(1.0f, static_cast<float>(burstIndex) / 10.0f);
        // Accelerates into a tighter flurry over successive shakes
        const double accelFactor = 1.35 - 0.85 * static_cast<double>(prog);
        interval *= std::clamp(accelFactor, 0.35, 1.5);
    }
    else if (algo == ShakeAlgorithm::NaturalWrist)
    {
        // Slight organic deceleration on velocity bursts
        if (totalBurstShakes > 0 && (src == ShakeSource::Velocity || (src == ShakeSource::Hybrid && controlLevel < 0.06f)))
        {
            const float prog = static_cast<float>(burstIndex) / static_cast<float>(std::max(1, totalBurstShakes));
            interval *= (1.0 + 0.32 * static_cast<double>(prog));
        }
    }

    // Humanize micro-timing jitter (except tight Tremolo Roll unless humanized)
    if (params.shakeHumanize > 0.001f)
    {
        const float jitterAmt = (algo == ShakeAlgorithm::TremoloRoll) ? params.shakeHumanize * 0.35f : params.shakeHumanize * 0.45f;
        const float randOffset = (nextRand() * 2.0f - 1.0f) * jitterAmt;
        interval *= static_cast<double>(1.0f + randOffset);
    }

    return std::max(sampleRate * 0.024, interval);
}

ShakeStepOutput ShakingEngine::processSample(const ParamSnapshot& params, double hostBpm) noexcept
{
    ShakeStepOutput out;
    const auto src  = static_cast<ShakeSource>(params.shakeSource);
    const auto algo = static_cast<ShakeAlgorithm>(params.shakeAlgo);
    const float intensity = std::clamp(params.shakeIntensity, 0.0f, 1.0f);

    // Decay visual energy smoothly every sample
    const float visualDecayCoeff = static_cast<float>(std::exp(-5.5 / sampleRate));
    visualEnergy *= visualDecayCoeff;

    // Resolve first-sample initialization after noteOn
    if (scheduledRemaining < 0)
    {
        if (src == ShakeSource::Velocity || src == ShakeSource::Hybrid)
        {
            if (baseVelocity < 0.20f || intensity < 0.05f || params.shakeMaxCount <= 1)
            {
                scheduledRemaining = 0;
            }
            else
            {
                const float norm = (baseVelocity - 0.18f) / 0.82f;
                const float scaled = std::pow(std::clamp(norm, 0.0f, 1.0f), 1.2f);
                scheduledRemaining = static_cast<int>(std::round(scaled * static_cast<float>(params.shakeMaxCount - 1) * intensity));
            }
            totalBurstShakes = scheduledRemaining;
        }
        else
        {
            scheduledRemaining = 0;
            totalBurstShakes = 0;
        }
        samplesUntilNext = computeEffectiveIntervalSamples(params, hostBpm, baseVelocity);
    }

    const float atPressure = hasPolyAT ? polyAT : chanAT;
    float continuousDrive = 0.0f;
    if (src == ShakeSource::ModWheel)
        continuousDrive = modWheel;
    else if (src == ShakeSource::PolyAftertouch)
        continuousDrive = atPressure;
    else if (src == ShakeSource::Hybrid)
        continuousDrive = std::max(modWheel, atPressure);

    const bool activeContinuous = (continuousDrive > 0.04f) && (noteHeld || sustained) && (intensity > 0.02f);
    const bool activeBurst = (scheduledRemaining > 0) && (noteHeld || sustained || params.handDamp < 0.45f);

    if (src == ShakeSource::SingleStrike || (!activeContinuous && !activeBurst))
    {
        out.visualShakeEnergy = visualEnergy;
        out.panSwing = bellAngle * 0.25f;
        return out;
    }

    const float activeDrive = activeContinuous ? (continuousDrive * intensity) : (baseVelocity * intensity);

    // Algorithm 1: Pendulum Bounce (2nd-order physical bell + clapper simulation)
    if (algo == ShakeAlgorithm::PendulumBounce)
    {
        const double dt = 1.0 / sampleRate;
        const double baseInterval = computeBaseIntervalSamples(params, hostBpm);
        const float driveHz = static_cast<float>(sampleRate / std::max(sampleRate * 0.03, baseInterval))
                              * (0.65f + 0.9f * activeDrive);

        wristPhase += static_cast<float>(2.0 * 3.14159265358979323846 * driveHz * dt);
        if (wristPhase > 6.283185307f)
            wristPhase -= 6.283185307f;

        if (activeBurst && !activeContinuous)
            pendulumBurstDrive *= static_cast<float>(std::exp(-1.1 * dt));

        const float torqueAmp = activeContinuous ? (continuousDrive * intensity) : (pendulumBurstDrive * intensity);
        const float targetBell = std::sin(wristPhase) * (0.28f + 0.55f * torqueAmp);

        // Bell follows wrist with spring-damper
        const float bellStiff = 420.0f;
        const float bellDamp = 18.0f;
        const float bellAcc = bellStiff * (targetBell - bellAngle) - bellDamp * bellVel;
        bellVel += bellAcc * static_cast<float>(dt);
        bellAngle += bellVel * static_cast<float>(dt);

        // Clapper hangs as inverted/free pendulum coupled to bell acceleration
        const float clapperStiff = 120.0f;
        const float clapperDamp = 3.2f;
        const float clapperAcc = -clapperStiff * clapperAngle - clapperDamp * clapperVel - 0.85f * bellAcc;
        clapperVel += clapperAcc * static_cast<float>(dt);
        clapperAngle += clapperVel * static_cast<float>(dt);

        if (pendulumCooldownSamples > 0)
            --pendulumCooldownSamples;

        const float relAngle = clapperAngle - bellAngle;
        constexpr float rimThreshold = 0.24f;
        if (std::abs(relAngle) >= rimThreshold && pendulumCooldownSamples <= 0)
        {
            const float relVel = std::abs(clapperVel - bellVel);
            if (relVel > 0.35f)
            {
                const float sideSign = (relAngle > 0.0f) ? 1.0f : -1.0f;
                clapperAngle = bellAngle + sideSign * (rimThreshold - 0.015f);
                // Elastic bounce off inner brass wall
                clapperVel = bellVel - (clapperVel - bellVel) * 0.56f;

                float hitVel = std::clamp(0.18f + 0.11f * relVel + 0.35f * torqueAmp, 0.12f, 1.0f);
                if (params.shakeHumanize > 0.01f)
                    hitVel = std::clamp(hitVel * (1.0f + (nextRand() * 2.0f - 1.0f) * 0.18f * params.shakeHumanize), 0.1f, 1.0f);

                out.struck = true;
                out.strikeVelocity = hitVel;
                ++totalStrikesFired;
                ++burstIndex;
                if (activeBurst && !activeContinuous && scheduledRemaining > 0)
                    --scheduledRemaining;

                pendulumCooldownSamples = static_cast<int>(sampleRate * (0.032 + 0.015 * nextRand() * params.shakeHumanize));
                visualEnergy = std::min(1.4f, visualEnergy + 0.6f * hitVel);
            }
        }

        out.panSwing = std::clamp(bellAngle * 0.45f, -0.45f, 0.45f);
        out.visualShakeEnergy = std::max(visualEnergy, std::min(1.2f, torqueAmp * 0.9f));
        return out;
    }

    // Timer-driven algorithms: NaturalWrist, TremoloRoll, Accelerando, DoubleTap
    if (doubleTapSecondPending)
    {
        doubleTapIntervalSamples -= 1.0;
        if (doubleTapIntervalSamples <= 0.0)
        {
            doubleTapSecondPending = false;
            float vel = baseVelocity * (0.65f + 0.25f * activeDrive);
            if (activeContinuous)
                vel = std::clamp(0.22f + 0.72f * activeDrive, 0.12f, 1.0f);
            vel = std::clamp(vel * 0.78f, 0.10f, 1.0f);

            out.struck = true;
            out.strikeVelocity = vel;
            strokeParity = 1 - strokeParity;
            ++totalStrikesFired;
            visualEnergy = std::min(1.4f, visualEnergy + 0.55f * vel);
        }
    }

    samplesUntilNext -= 1.0;
    if (samplesUntilNext <= 0.0)
    {
        if (activeBurst && !activeContinuous && scheduledRemaining > 0)
            --scheduledRemaining;

        ++burstIndex;
        ++totalStrikesFired;

        float strikeVel = baseVelocity;
        if (activeContinuous)
        {
            strikeVel = std::clamp(0.20f + 0.78f * continuousDrive * intensity, 0.10f, 1.0f);
        }
        else if (totalBurstShakes > 0)
        {
            const float prog = static_cast<float>(burstIndex) / static_cast<float>(std::max(1, totalBurstShakes));
            const float taperGain = std::clamp(1.0f + params.shakeTaper * prog, 0.15f, 1.35f);
            strikeVel = std::clamp(baseVelocity * taperGain * (0.72f + 0.28f * intensity), 0.10f, 1.0f);
        }

        if (algo == ShakeAlgorithm::NaturalWrist && (strokeParity % 2 == 1))
            strikeVel *= 0.80f; // back-stroke softer than forward stroke

        if (params.shakeHumanize > 0.001f)
            strikeVel *= (1.0f + (nextRand() * 2.0f - 1.0f) * 0.22f * params.shakeHumanize);

        strikeVel = std::clamp(strikeVel, 0.08f, 1.0f);

        out.struck = true;
        out.strikeVelocity = strikeVel;
        strokeParity = 1 - strokeParity;
        visualEnergy = std::min(1.4f, visualEnergy + 0.65f * strikeVel);

        const double nextInterval = computeEffectiveIntervalSamples(params, hostBpm, activeDrive);
        samplesUntilNext = nextInterval;

        if (algo == ShakeAlgorithm::DoubleTap)
        {
            doubleTapSecondPending = true;
            doubleTapIntervalSamples = std::max(sampleRate * 0.025, nextInterval * 0.28);
        }
    }

    // Smooth visual swing & energy while shaking
    bellAngle = (strokeParity == 0 ? 1.0f : -1.0f) * 0.25f * activeDrive;
    out.panSwing = bellAngle * 0.35f;
    out.visualShakeEnergy = std::max(visualEnergy, activeContinuous ? (0.4f + 0.8f * activeDrive) : visualEnergy);
    return out;
}

} // namespace BellRoom
