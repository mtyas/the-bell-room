#pragma once

#include "Parameters.h"
#include <cstdint>
#include <cmath>
#include <algorithm>

namespace BellRoom
{

struct ShakeStepOutput
{
    bool struck = false;
    float strikeVelocity = 0.0f;
    float panSwing = 0.0f;
    float visualShakeEnergy = 0.0f;
};

class ShakingEngine
{
public:
    void prepare(double newSampleRate) noexcept;
    void reset() noexcept;

    void noteOn(float initialVelocity, uint32_t seed) noexcept;
    void noteOff(bool sustainPedalDown) noexcept;
    void setSustain(bool down) noexcept;
    void setPolyAftertouch(float pressure) noexcept;
    void setChannelAftertouch(float pressure) noexcept;
    void setModWheel(float value) noexcept;

    // Advance by 1 sample; returns trigger & swing info
    ShakeStepOutput processSample(const ParamSnapshot& params, double hostBpm) noexcept;

    int getTotalStrikesFired() const noexcept { return totalStrikesFired; }
    float getCurrentShakeEnergy() const noexcept { return visualEnergy; }
    bool isNoteHeldOrSustained() const noexcept { return noteHeld || sustained; }

private:
    float nextRand() noexcept;
    double computeBaseIntervalSamples(const ParamSnapshot& params, double hostBpm) const noexcept;
    double computeEffectiveIntervalSamples(const ParamSnapshot& params, double hostBpm, float controlLevel) noexcept;

    double sampleRate = 48000.0;
    bool noteHeld = false;
    bool sustained = false;

    float baseVelocity = 0.8f;
    float modWheel = 0.0f;
    float polyAT = 0.0f;
    float chanAT = 0.0f;
    bool hasPolyAT = false;

    // Burst tracking for Velocity & Hybrid modes
    int scheduledRemaining = 0;
    int totalBurstShakes = 0;
    int burstIndex = 0;
    int totalStrikesFired = 0;
    int strokeParity = 0; // alternates push/pull

    // Timer-based algorithms
    double samplesUntilNext = 0.0;
    bool doubleTapSecondPending = false;
    double doubleTapIntervalSamples = 0.0;

    // 2nd-order Pendulum Bounce physical simulation
    float wristPhase = 0.0f;
    float bellAngle = 0.0f;
    float bellVel = 0.0f;
    float clapperAngle = 0.0f;
    float clapperVel = 0.0f;
    int pendulumCooldownSamples = 0;
    float pendulumBurstDrive = 0.0f;

    float visualEnergy = 0.0f;
    uint32_t rngState = 0x13579BDFu;
};

} // namespace BellRoom
