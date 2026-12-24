#pragma once

#include "Parameters.h"
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

namespace BellRoom
{

class RoomReverb
{
public:
    void prepare(double newSampleRate) noexcept;
    void reset() noexcept;

    void processBlock(float* left, float* right, int numSamples, const ParamSnapshot& params,
                      const float* spaceLeft = nullptr, const float* spaceRight = nullptr) noexcept;

private:
    static constexpr int kNumFdn = 8;
    static constexpr int kNumWalls = 6;
    static constexpr int kMaxDelaySamples = 16384; // plenty up to 192kHz
    static constexpr int kMaxPreDelaySamples = 32768;
    static constexpr int kShimmerGrainSize = 2048;

    double sampleRate = 48000.0;

    // Input history buffer for virtual microphone direct path & 6-wall image-source reflections
    std::vector<float> preDelayL, preDelayR;
    int preDelayWrite = 0;

    // Smoothed direct & early reflection delay lines (zipper-free mic placement dragging)
    float smoothDirectDelayL = 100.0f;
    float smoothDirectDelayR = 100.0f;
    std::array<float, kNumWalls> smoothWallDelayL {};
    std::array<float, kNumWalls> smoothWallDelayR {};

    // Direct air absorption, binaural head-shadow & proximity low-shelf filters
    float airLpL = 0.0f, airLpR = 0.0f;
    float proxLpL = 0.0f, proxLpR = 0.0f;
    float binauralLpL = 0.0f, binauralLpR = 0.0f;

    // 6-wall reflection absorption LP states
    std::array<float, kNumWalls> wallLpL {};
    std::array<float, kNumWalls> wallLpR {};

    // 8-channel Hadamard FDN
    struct FdnChannel
    {
        std::vector<float> buffer;
        int writeIdx = 0;
        int baseLen = 1000;
        float lpState = 0.0f;
        float dcX1 = 0.0f, dcY1 = 0.0f;
        float lfoPhase = 0.0f;
    };
    std::array<FdnChannel, kNumFdn> fdn;

    // Dual-head +12st Octave Shimmer pitch shifter
    std::vector<float> shimmerBufL, shimmerBufR;
    int shimmerWrite = 0;
    double shimmerPhaseA = 0.0;
    double shimmerPhaseB = 0.5;
    float shimmerFbL = 0.0f, shimmerFbR = 0.0f;

    // Sympathetic resonance stereo tuned comb halo
    std::vector<float> sympBufL, sympBufR;
    int sympWrite = 0;
    float sympLpL = 0.0f, sympLpR = 0.0f;

    // Output glue compressor + fast peak limiter
    float compEnv = 0.0f;
    float peakLimEnv = 0.0f;
};

} // namespace BellRoom
