#pragma once

#include <array>
#include <cmath>

namespace BellRoom
{

/** The bells standing on the table: they aren't struck, but answer when another bell sounds one of their partials. */
class SympatheticBells
{
public:
    static constexpr int kBells = 16;
    static constexpr int kModes = 3;

    void prepare(double newSampleRate) noexcept { sampleRate = newSampleRate; frequencies.fill(0.0f); reset(); }
    void reset() noexcept { re.fill(0.0f); im.fill(0.0f); quiet = true; }

    void setBell(int bell, float hz) noexcept
    {
        if (frequencies[static_cast<size_t>(bell)] == hz)
            return;
        frequencies[static_cast<size_t>(bell)] = hz;
        static constexpr std::array<float, kModes> ratios { 1.0f, 2.0f, 3.0f };
        static constexpr std::array<double, kModes> seconds { 5.0, 3.4, 2.4 };
        for (int m = 0; m < kModes; ++m)
        {
            const auto i = static_cast<size_t>(bell * kModes + m);
            const double f = static_cast<double>(hz * ratios[static_cast<size_t>(m)]);
            const double r = f < sampleRate * 0.45 ? std::exp(-6.91 / (seconds[static_cast<size_t>(m)] * sampleRate)) : 0.0;
            const double w = 6.283185307179586 * f / sampleRate;
            cosw[i] = static_cast<float>(r * std::cos(w));
            sinw[i] = static_cast<float>(r * std::sin(w));
            drive[i] = r > 0.0 ? static_cast<float>((1.0 - r) * 7.0) : 0.0f;
        }
    }

    /** ringing: bells that have been struck and so sound by themselves */
    void process(float* left, float* right, int numSamples, float level, int bells, uint32_t ringing) noexcept
    {
        if (level <= 0.0f)
        {
            if (!quiet) reset();
            return;
        }
        quiet = false;
        std::array<float, kBells * kModes> g {};
        std::array<float, kBells> panL {}, panR {};
        for (int b = 0; b < kBells; ++b)
        {
            const float pan = (static_cast<float>(b % 4) - 1.5f) * 0.4f;
            panL[static_cast<size_t>(b)] = std::sqrt(0.5f - 0.5f * pan) * level;
            panR[static_cast<size_t>(b)] = std::sqrt(0.5f + 0.5f * pan) * level;
            for (int m = 0; m < kModes; ++m)
            {
                const auto i = static_cast<size_t>(b * kModes + m);
                g[i] = b < bells && ((ringing >> b) & 1u) == 0 ? drive[i] : 0.0f;
            }
        }
        for (int n = 0; n < numSamples; ++n)
        {
            const float in = 0.5f * (left[n] + right[n]);
            float outL = 0.0f, outR = 0.0f;
            for (size_t b = 0; b < kBells; ++b)
            {
                float sum = 0.0f;
                for (size_t i = b * kModes; i < (b + 1) * kModes; ++i)
                {
                    const float r = re[i] * cosw[i] - im[i] * sinw[i] + in * g[i];
                    im[i] = re[i] * sinw[i] + im[i] * cosw[i];
                    re[i] = r;
                    sum += r;
                }
                outL += sum * panL[b];
                outR += sum * panR[b];
            }
            left[n] += outL;
            right[n] += outR;
        }
    }

private:
    double sampleRate = 48000.0;
    bool quiet = true;
    std::array<float, kBells> frequencies {};
    std::array<float, kBells * kModes> re {}, im {}, cosw {}, sinw {}, drive {};
};

} // namespace BellRoom
