#if defined(_WIN32)
 #define NOMINMAX
 #include <windows.h>
#elif defined(__APPLE__)
 #include <dlfcn.h>
#endif
#include "../Source/PluginProcessor.h"
#include <clap/clap.h>
#include <juce_core/juce_core.h>
#include <iostream>
#include <cmath>
#include <cassert>

using namespace BellRoom;

bool runFeatureTests(const juce::String& part); // FeatureTests.cpp

namespace
{
    void setParam(BellRoomAudioProcessor& proc, const char* id, float plain)
    {
        if (auto* p = proc.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(plain));
    }

    struct RenderStats
    {
        float peak = 0.0f;
        double rms = 0.0;
        bool allFinite = true;
    };

    RenderStats renderDuration(BellRoomAudioProcessor& proc, double sr, int blockSize, int totalSamples,
                               const std::vector<std::pair<int, juce::MidiMessage>>& events)
    {
        RenderStats stats;
        juce::AudioBuffer<float> buf(2, blockSize);
        double sumSq = 0.0;
        int count = 0;

        for (int pos = 0; pos < totalSamples; pos += blockSize)
        {
            const int n = std::min(blockSize, totalSamples - pos);
            buf.setSize(2, n, false, false, true);
            buf.clear();

            juce::MidiBuffer midi;
            for (const auto& [sampleIdx, msg] : events)
            {
                if (sampleIdx >= pos && sampleIdx < pos + n)
                    midi.addEvent(msg, sampleIdx - pos);
            }

            proc.processBlock(buf, midi);

            for (int ch = 0; ch < 2; ++ch)
            {
                const float* ptr = buf.getReadPointer(ch);
                for (int i = 0; i < n; ++i)
                {
                    if (!std::isfinite(ptr[i]))
                        stats.allFinite = false;
                    const float a = std::abs(ptr[i]);
                    stats.peak = std::max(stats.peak, a);
                    sumSq += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
                    ++count;
                }
            }
        }
        stats.rms = (count > 0) ? std::sqrt(sumSq / static_cast<double>(count)) : 0.0;
        return stats;
    }

    void require(bool cond, const char* msg)
    {
        if (!cond)
        {
            std::cerr << "[FAIL] " << msg << "\n";
            std::exit(1);
        }
        std::cout << "[PASS] " << msg << "\n";
    }
}

int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    // With an argument, only that part of the feature tests: "ringing", "spaces"...
    if (argc > 1)
        return runFeatureTests(argv[1]) ? 0 : 1;

    // 1. Embedded SampleBank verification
    {
        SampleBank bank;
        require(bank.getLoadedSampleCount() == 18, "SampleBank loads all 18 embedded 48kHz WAV files");
        auto ref = bank.getSamplePair(0, 72);
        require(ref.softData != nullptr && ref.hardData != nullptr && ref.numSamples == 384000,
                "Handbell C5 sample pair has 384000 frames");
    }

    // 2. Velocity-controlled shaking: high velocity produces significantly more shakes than low velocity
    {
        BellRoomAudioProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        setParam(proc, ParamIDs::shakeSource, 1.0f); // Velocity
        setParam(proc, ParamIDs::shakeAlgo, 0.0f);   // Natural Wrist
        setParam(proc, ParamIDs::shakeRate, 10.0f);
        setParam(proc, ParamIDs::shakeMaxCount, 10.0f);
        setParam(proc, ParamIDs::shakeIntensity, 100.0f);

        // Low velocity (0.14 -> ~18)
        renderDuration(proc, 48000.0, 256, 48000, {
            { 0, juce::MidiMessage::noteOn(1, 72, 0.14f) }
        });
        const int lowStrikes = proc.getSynth().getVoiceStrikeCountForNote(72);

        proc.releaseResources();
        proc.prepareToPlay(48000.0, 256);

        // High velocity (0.98 -> ~125)
        renderDuration(proc, 48000.0, 256, 48000, {
            { 0, juce::MidiMessage::noteOn(1, 72, 0.98f) }
        });
        const int highStrikes = proc.getSynth().getVoiceStrikeCountForNote(72);

        std::cout << "  Velocity shakes: low=" << lowStrikes << " high=" << highStrikes << "\n";
        require(lowStrikes == 1 && highStrikes >= 6,
                "Velocity shake mode produces 1 strike at low velocity and >=6 shakes at high velocity");
    }

    // 3. Mod Wheel shaking control
    {
        BellRoomAudioProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        setParam(proc, ParamIDs::shakeSource, 2.0f); // Mod Wheel
        setParam(proc, ParamIDs::shakeRate, 8.0f);
        setParam(proc, ParamIDs::shakeIntensity, 100.0f);

        // CC1 = 0 -> single strike
        renderDuration(proc, 48000.0, 256, 36000, {
            { 0, juce::MidiMessage::controllerEvent(1, 1, 0) },
            { 10, juce::MidiMessage::noteOn(1, 72, 0.8f) }
        });
        const int zeroModStrikes = proc.getSynth().getVoiceStrikeCountForNote(72);

        // Raise Mod Wheel to 127 while held -> continuous shaking!
        renderDuration(proc, 48000.0, 256, 48000, {
            { 0, juce::MidiMessage::controllerEvent(1, 1, 127) }
        });
        const int fullModStrikes = proc.getSynth().getVoiceStrikeCountForNote(72);

        std::cout << "  ModWheel strikes: CC1=0 -> " << zeroModStrikes << ", after CC1=127 -> " << fullModStrikes << "\n";
        require(zeroModStrikes == 1 && fullModStrikes >= 7,
                "Mod Wheel mode holds at 1 strike when CC1=0 and shakes continuously when CC1=127");
    }

    // 4. Polyphonic Aftertouch per-note shaking isolation
    {
        BellRoomAudioProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        setParam(proc, ParamIDs::shakeSource, 3.0f); // Poly Aftertouch
        setParam(proc, ParamIDs::shakeRate, 9.0f);
        setParam(proc, ParamIDs::shakeIntensity, 100.0f);

        renderDuration(proc, 48000.0, 256, 48000, {
            { 0, juce::MidiMessage::noteOn(1, 72, 0.75f) },
            { 0, juce::MidiMessage::noteOn(1, 76, 0.75f) },
            { 100, juce::MidiMessage::aftertouchChange(1, 72, 120) },
            { 100, juce::MidiMessage::aftertouchChange(1, 76, 0) }
        });

        const int strikesC5 = proc.getSynth().getVoiceStrikeCountForNote(72);
        const int strikesE5 = proc.getSynth().getVoiceStrikeCountForNote(76);
        std::cout << "  Poly AT isolation: C5(pressure=120)=" << strikesC5 << ", E5(pressure=0)=" << strikesE5 << "\n";
        require(strikesC5 >= 6 && strikesE5 == 1,
                "Poly Aftertouch shakes only the pressured note (C5) while E5 remains single-strike");
    }

    // 5. All 5 Shaking Algorithms produce bounded, non-silent audio
    for (int algo = 0; algo < 5; ++algo)
    {
        BellRoomAudioProcessor proc;
        proc.prepareToPlay(48000.0, 256);
        setParam(proc, ParamIDs::shakeSource, 1.0f);
        setParam(proc, ParamIDs::shakeAlgo, static_cast<float>(algo));
        setParam(proc, ParamIDs::shakeRate, 9.0f);
        setParam(proc, ParamIDs::shakeMaxCount, 8.0f);

        auto stats = renderDuration(proc, 48000.0, 256, 48000, {
            { 0, juce::MidiMessage::noteOn(1, 72, 0.95f) }
        });
        require(stats.allFinite && stats.rms > 0.002 && stats.peak <= 1.0f,
                ("Shaking algorithm " + std::to_string(algo) + " renders finite, non-silent, bounded audio").c_str());
    }

    // 6. All Factory Presets & Bell Forge extremes + multi-sample-rate check
    {
        BellRoomAudioProcessor proc;
        const int nPresets = proc.getNumPrograms();
        require(nPresets == 78, "78 factory presets available");

        for (int p = 0; p < nPresets; ++p)
        {
            proc.prepareToPlay(48000.0, 256);
            proc.applyPreset(p);
            auto stats = renderDuration(proc, 48000.0, 256, 24000, {
                { 0, juce::MidiMessage::noteOn(1, 72, 0.9f) },
                { 4000, juce::MidiMessage::controllerEvent(1, 1, 90) },
                { 4000, juce::MidiMessage::aftertouchChange(1, 72, 90) }
            });
            require(stats.allFinite && stats.rms > 0.0005 && stats.peak <= 1.0f,
                    ("Preset " + std::to_string(p) + " (" + proc.getProgramName(p).toStdString() + ") renders cleanly").c_str());
        }

        // Multi-sample rate & block size stability
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            proc.prepareToPlay(sr, 64);
            proc.applyPreset(10); // Ethereal Shimmer Halo (with octave shimmer!)
            auto stats = renderDuration(proc, sr, 64, static_cast<int>(sr * 0.5), {
                { 0, juce::MidiMessage::noteOn(1, 72, 0.95f) }
            });
            require(stats.allFinite && stats.rms > 0.001 && stats.peak <= 1.0f,
                    ("96k/48k/44.1k stability check at " + std::to_string(static_cast<int>(sr)) + "Hz").c_str());
        }
    }

    // 7. State serialization round-trip
    {
        BellRoomAudioProcessor p1;
        p1.applyPreset(7); // Sleigh Bell Flurry
        setParam(p1, ParamIDs::shakeRate, 13.75f);
        setParam(p1, ParamIDs::tierceTune, -0.62f);

        juce::MemoryBlock state;
        p1.getStateInformation(state);

        BellRoomAudioProcessor p2;
        p2.setStateInformation(state.getData(), static_cast<int>(state.getSize()));

        auto getVal = [](BellRoomAudioProcessor& p, const char* id) {
            auto* prm = p.getAPVTS().getParameter(id);
            return prm->convertFrom0to1(prm->getValue());
        };
        require(std::abs(getVal(p2, ParamIDs::shakeRate) - 13.75f) < 0.1f &&
                std::abs(getVal(p2, ParamIDs::tierceTune) - (-0.62f)) < 0.02f &&
                p2.getCurrentProgram() == 7,
                "APVTS getStateInformation / setStateInformation preserves parameters & program");
    }

    // 7b. Organic Zero-Click Attack, Strike-to-Strike Variation & Clapper Material Differentiation
    {
        auto renderSamplesVec = [](BellRoomAudioProcessor& p, int totalSamples, const std::vector<std::pair<int, juce::MidiMessage>>& events)
        {
            std::vector<float> mono(static_cast<size_t>(totalSamples), 0.0f);
            const int blockSize = 128;
            juce::AudioBuffer<float> buf(2, blockSize);
            for (int pos = 0; pos < totalSamples; pos += blockSize)
            {
                const int n = std::min(blockSize, totalSamples - pos);
                buf.setSize(2, n, false, false, true);
                buf.clear();
                juce::MidiBuffer midi;
                for (const auto& [sIdx, msg] : events)
                    if (sIdx >= pos && sIdx < pos + n)
                        midi.addEvent(msg, sIdx - pos);
                p.processBlock(buf, midi);
                const float* l = buf.getReadPointer(0);
                const float* r = buf.getReadPointer(1);
                for (int i = 0; i < n; ++i)
                    mono[static_cast<size_t>(pos + i)] = 0.5f * (l[i] + r[i]);
            }
            return mono;
        };

        // Test A: Zero-Click Onset on pure modal + max clapper + jingle
        BellRoomAudioProcessor procClick;
        procClick.prepareToPlay(48000.0, 128);
        setParam(procClick, ParamIDs::shakeSource, 0.0f); // Single Strike
        setParam(procClick, ParamIDs::sampleMix, 0.0f);   // Pure modal
        setParam(procClick, ParamIDs::clapperType, 0.0f); // Brass Ball
        setParam(procClick, ParamIDs::clapperLevel, 100.0f);
        setParam(procClick, ParamIDs::jingleAmount, 60.0f);
        setParam(procClick, ParamIDs::attackMs, 2.0f);
        setParam(procClick, ParamIDs::reverbMix, 0.0f);

        auto onset = renderSamplesVec(procClick, 2400, { { 0, juce::MidiMessage::noteOn(1, 72, 0.95f) } });
        float maxStep = 0.0f;
        double sum0to10 = 0.0, sum10to50 = 0.0;
        for (size_t i = 0; i < onset.size(); ++i)
        {
            if (i > 0 && i < 480)
                maxStep = std::max(maxStep, std::abs(onset[i] - onset[i - 1]));
            if (i < 480) sum0to10 += static_cast<double>(onset[i]) * onset[i];
            else sum10to50 += static_cast<double>(onset[i]) * onset[i];
        }
        const double rms0to10 = std::sqrt(sum0to10 / 480.0);
        const double rms10to50 = std::sqrt(sum10to50 / 1920.0);
        std::cout << "  Onset y[0]=" << onset[0] << " maxStep10ms=" << maxStep
                  << " rms(0-10ms)=" << rms0to10 << " rms(10-50ms)=" << rms10to50 << "\n";
        require(std::abs(onset[0]) < 0.015f && maxStep < 0.18f && rms0to10 >= 0.35 * rms10to50,
                "Pure modal + max clapper onset is crisp/unmuffled with zero sample-0 click");

        // Test B: Organic Strike-to-Strike Variation (two consecutive identical-velocity C5 notes differ subtly)
        BellRoomAudioProcessor procVar;
        procVar.prepareToPlay(48000.0, 128);
        setParam(procVar, ParamIDs::shakeSource, 0.0f);
        setParam(procVar, ParamIDs::sampleMix, 45.0f);
        setParam(procVar, ParamIDs::clapperLevel, 55.0f);
        setParam(procVar, ParamIDs::reverbMix, 0.0f);

        auto hit1 = renderSamplesVec(procVar, 1920, { { 0, juce::MidiMessage::noteOn(1, 72, 0.85f) } });
        procVar.releaseResources();
        procVar.prepareToPlay(48000.0, 128);
        // Trigger a note first to advance ageCounter/RNG
        renderSamplesVec(procVar, 256, { { 0, juce::MidiMessage::noteOn(1, 74, 0.85f) } });
        procVar.releaseResources();
        procVar.prepareToPlay(48000.0, 128);
        auto hit2 = renderSamplesVec(procVar, 1920, { { 0, juce::MidiMessage::noteOn(1, 72, 0.85f) } });

        double diffSq = 0.0, refSq = 0.0;
        for (size_t i = 0; i < hit1.size(); ++i)
        {
            const double d = static_cast<double>(hit1[i] - hit2[i]);
            diffSq += d * d;
            refSq += static_cast<double>(hit1[i]) * static_cast<double>(hit1[i]);
        }
        const double normDiff = std::sqrt(diffSq / std::max(1e-9, refSq));
        std::cout << "  Consecutive strike normalized waveform diff=" << normDiff << "\n";
        require(normDiff > 0.05,
                "Consecutive identical-velocity strikes exhibit natural organic attack variation");

        // Test C: Clapper Material Differentiation (Soft Felt vs Hard Steel HF energy & Bowed Swell gradual rise)
        auto measureHFDerivRms = [&](int clapperType, float attackMsVal)
        {
            BellRoomAudioProcessor p;
            p.prepareToPlay(48000.0, 128);
            setParam(p, ParamIDs::shakeSource, 0.0f);
            setParam(p, ParamIDs::sampleMix, 0.0f);
            setParam(p, ParamIDs::clapperType, static_cast<float>(clapperType));
            setParam(p, ParamIDs::clapperLevel, 80.0f);
            setParam(p, ParamIDs::jingleAmount, 0.0f);
            setParam(p, ParamIDs::attackMs, attackMsVal);
            setParam(p, ParamIDs::reverbMix, 0.0f);
            auto buf = renderSamplesVec(p, 960, { { 0, juce::MidiMessage::noteOn(1, 72, 0.90f) } }); // first 20ms attack transient
            double derivSq = 0.0;
            float earlyPeak = 0.0f;
            for (size_t i = 1; i < buf.size(); ++i)
            {
                const double d = static_cast<double>(buf[i] - buf[i - 1]);
                derivSq += d * d;
                if (i >= 96 && i < 384) earlyPeak = std::max(earlyPeak, std::abs(buf[i])); // 2-8ms
            }
            return std::pair<double, float>{ std::sqrt(derivSq / buf.size()), earlyPeak };
        };

        const auto [hfSteel, peakSteel] = measureHFDerivRms(1, 1.5f);   // Hard Steel
        const auto [hfFelt,  peakFelt]  = measureHFDerivRms(2, 2.0f);   // Soft Felt
        const auto [hfBowed, peakBowed] = measureHFDerivRms(5, 180.0f); // Bowed Swell
        std::cout << "  Clapper HF deriv RMS: Steel=" << hfSteel << " Felt=" << hfFelt
                  << " | earlyPeak2-8ms: Steel=" << peakSteel << " Bowed=" << peakBowed << "\n";
        require(hfFelt < hfSteel * 0.85 && peakBowed < peakSteel * 0.25f,
                "Soft Felt has significantly warmer HF attack than Hard Steel and Bowed Swell swells gently");

        // Test D: Coupled Doppler Vibrato + Tremolo Verification
        {
            auto renderDoppler = [&](float amt, float mix)
            {
                BellRoomAudioProcessor p;
                p.prepareToPlay(48000.0, 128);
                setParam(p, ParamIDs::shakeSource, 0.0f);
                setParam(p, ParamIDs::sampleMix, 0.0f);
                setParam(p, ParamIDs::reverbMix, 0.0f);
                setParam(p, ParamIDs::dopplerAmount, amt);
                setParam(p, ParamIDs::dopplerRate, 4.0f);
                setParam(p, ParamIDs::dopplerMix, mix);
                return renderSamplesVec(p, 24000, { { 0, juce::MidiMessage::noteOn(1, 72, 0.9f) } });
            };

            auto dryVec  = renderDoppler(0.0f, 0.0f);
            auto tremVec = renderDoppler(90.0f, 100.0f);  // Pure distance tremolo
            auto vibVec  = renderDoppler(90.0f, -100.0f); // Pure Doppler vibrato
            auto coupVec = renderDoppler(75.0f, 0.0f);    // Coupled 50/50

            // Measure RMS modulation across 62.5ms windows (4Hz half-cycles) on tremVec vs dryVec
            auto windowRms = [](const std::vector<float>& v, int start, int len) {
                double s = 0.0;
                for (int i = start; i < start + len; ++i) s += static_cast<double>(v[i]) * v[i];
                return std::sqrt(s / len);
            };
            double minR = 1e9, maxR = 0.0;
            for (int w = 2; w < 12; ++w)
            {
                const double r = windowRms(tremVec, w * 1500, 1500);
                minR = std::min(minR, r);
                maxR = std::max(maxR, r);
            }
            double vibDiff = 0.0;
            for (size_t i = 2400; i < 12000; ++i)
                vibDiff += std::abs(vibVec[i] - dryVec[i]);
            vibDiff /= 9600.0;

            float coupPeak = 0.0f;
            bool coupFinite = true;
            for (float x : coupVec) { if (!std::isfinite(x)) coupFinite = false; coupPeak = std::max(coupPeak, std::abs(x)); }

            std::cout << "  Doppler Tremolo ratio=" << (maxR / std::max(1e-6, minR))
                      << " VibMeanDiff=" << vibDiff << " CoupledPeak=" << coupPeak << "\n";
            require((maxR / std::max(1e-6, minR)) > 1.20 && vibDiff > 0.01 && coupFinite && coupPeak <= 1.0f,
                    "Doppler Tremolo modulates amplitude, Vibrato modulates phase/pitch, and Coupled mode is bounded");
        }

        // Test E: Virtual Mic Placement (Close vs Far, Left vs Right, Configs & Surfaces)
        {
            auto renderStereoMic = [&](float dist, float pan, int cfg, int surf)
            {
                BellRoomAudioProcessor p;
                p.prepareToPlay(48000.0, 128);
                setParam(p, ParamIDs::shakeSource, 0.0f);
                setParam(p, ParamIDs::sampleMix, 50.0f);
                setParam(p, ParamIDs::dopplerAmount, 0.0f);
                setParam(p, ParamIDs::reverbMix, 42.0f);
                setParam(p, ParamIDs::micDistance, dist);
                setParam(p, ParamIDs::micPan, pan);
                setParam(p, ParamIDs::micConfig, static_cast<float>(cfg));
                setParam(p, ParamIDs::roomSurface, static_cast<float>(surf));

                const int total = 24000;
                std::vector<float> outL(total), outR(total);
                juce::AudioBuffer<float> buf(2, 128);
                for (int pos = 0; pos < total; pos += 128)
                {
                    const int n = std::min(128, total - pos);
                    buf.setSize(2, n, false, false, true);
                    buf.clear();
                    juce::MidiBuffer midi;
                    if (pos == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 72, 0.9f), 0);
                    p.processBlock(buf, midi);
                    std::copy(buf.getReadPointer(0), buf.getReadPointer(0) + n, outL.begin() + pos);
                    std::copy(buf.getReadPointer(1), buf.getReadPointer(1) + n, outR.begin() + pos);
                }
                return std::pair{ outL, outR };
            };

            auto [closeL, closeR] = renderStereoMic(0.35f, 0.0f, 1, 0);
            auto [farL,   farR]   = renderStereoMic(5.20f, 0.0f, 1, 1);
            auto [leftL,  leftR]  = renderStereoMic(1.40f, -0.85f, 1, 0);
            auto [rightL, rightR] = renderStereoMic(1.40f,  0.85f, 1, 0);

            auto rmsRange = [](const std::vector<float>& v, int s, int e) {
                double acc = 0.0;
                for (int i = s; i < e; ++i) acc += static_cast<double>(v[i]) * v[i];
                return std::sqrt(acc / std::max(1, e - s));
            };

            const double closeEarly = rmsRange(closeL, 0, 2400);
            const double farEarly   = rmsRange(farL, 0, 2400);
            const double leftRatio  = rmsRange(leftL, 0, 4800) / std::max(1e-6, rmsRange(leftR, 0, 4800));
            const double rightRatio = rmsRange(rightL, 0, 4800) / std::max(1e-6, rmsRange(rightR, 0, 4800));

            std::cout << "  Mic CloseEarly=" << closeEarly << " FarEarly=" << farEarly
                      << " | MicLeft L/R=" << leftRatio << " MicRight L/R=" << rightRatio << "\n";
            // Physically: moving mic left (-0.85) puts the centered bells to the RIGHT of the mic (R louder -> L/R < 1),
            // and moving mic right (+0.85) puts the bells to the LEFT of the mic (L louder -> L/R > 1)!
            require(closeEarly > farEarly * 1.25 && leftRatio < 0.95 && rightRatio > 1.05,
                    "Virtual Mic distance attenuates direct sound and mic Pan shifts stereo L/R balance physically");

            for (int cfg = 0; cfg < 5; ++cfg)
            {
                for (int surf = 0; surf < 4; ++surf)
                {
                    auto [l, r] = renderStereoMic(1.5f, 0.2f, cfg, surf);
                    bool ok = true;
                    float pk = 0.0f;
                    for (size_t i = 0; i < l.size(); ++i)
                    {
                        if (!std::isfinite(l[i]) || !std::isfinite(r[i])) ok = false;
                        pk = std::max(pk, std::max(std::abs(l[i]), std::abs(r[i])));
                    }
                    require(ok && pk > 0.005f && pk <= 1.0f,
                            ("MicConfig " + std::to_string(cfg) + " x Surface " + std::to_string(surf) + " renders cleanly").c_str());
                }
            }
        }
        // Test F: Heavy 8-note Dark Temple Gong Polyphony Headroom & Zero-Clipping Check
        {
            BellRoomAudioProcessor procGong;
            procGong.prepareToPlay(48000.0, 256);
            procGong.applyPreset(14); // Dark Temple Gong

            std::vector<std::pair<int, juce::MidiMessage>> chord;
            const std::array<int, 8> gongNotes { 48, 55, 60, 62, 64, 67, 71, 72 };
            for (int n : gongNotes)
                chord.emplace_back(0, juce::MidiMessage::noteOn(1, n, 0.98f));
            chord.emplace_back(200, juce::MidiMessage::controllerEvent(1, 1, 100));

            const int total = 72000;
            std::vector<float> outL(total), outR(total);
            juce::AudioBuffer<float> buf(2, 256);
            for (int pos = 0; pos < total; pos += 256)
            {
                const int n = std::min(256, total - pos);
                buf.setSize(2, n, false, false, true);
                buf.clear();
                juce::MidiBuffer midi;
                for (const auto& [sIdx, msg] : chord)
                    if (sIdx >= pos && sIdx < pos + n)
                        midi.addEvent(msg, sIdx - pos);
                procGong.processBlock(buf, midi);
                std::copy(buf.getReadPointer(0), buf.getReadPointer(0) + n, outL.begin() + pos);
                std::copy(buf.getReadPointer(1), buf.getReadPointer(1) + n, outR.begin() + pos);
            }

            bool allFinite = true;
            float maxPeak = 0.0f;
            float maxStep = 0.0f;
            double sumSq = 0.0;
            for (int i = 0; i < total; ++i)
            {
                if (!std::isfinite(outL[i]) || !std::isfinite(outR[i])) allFinite = false;
                maxPeak = std::max(maxPeak, std::max(std::abs(outL[i]), std::abs(outR[i])));
                if (i > 0)
                {
                    maxStep = std::max(maxStep, std::abs(outL[i] - outL[i - 1]));
                    maxStep = std::max(maxStep, std::abs(outR[i] - outR[i - 1]));
                }
                sumSq += 0.5 * (static_cast<double>(outL[i]) * outL[i] + static_cast<double>(outR[i]) * outR[i]);
            }
            const double rms = std::sqrt(sumSq / total);
            std::cout << "  8-note Dark Temple Gong Chord: peak=" << maxPeak << " rms=" << rms << " maxStep=" << maxStep << "\n";
            require(allFinite && maxPeak <= 0.985f && rms > 0.02 && maxStep < 0.25f,
                    "8-note Dark Temple Gong chord with Mod Wheel stays clean without clipping");
        }
    }

    // 7c. Bell sets, techniques, change ringing, own sounds, spaces, outputs, MPE, tuning, phone
    require(runFeatureTests({}), "Bell sets, techniques, ringing and the rest of the newer features");

    // 8. Dynamic binary verification of built CLAP & VST3 plugins
    {
#if defined(_WIN32)
        const juce::File exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const juce::File artefactsDir = exeDir.getParentDirectory().getChildFile("BellRoomPlugin_artefacts").getChildFile("Release");

        const juce::File clapFile = artefactsDir.getChildFile("CLAP").getChildFile("The Bell Room.clap");
        if (clapFile.existsAsFile())
        {
            HMODULE hClap = LoadLibraryA(clapFile.getFullPathName().toRawUTF8());
            require(hClap != nullptr, "LoadLibrary succeeds on The Bell Room.clap");
            auto* entry = reinterpret_cast<const clap_plugin_entry_t*>(GetProcAddress(hClap, "clap_entry"));
            require(entry != nullptr, "clap_entry symbol exported in The Bell Room.clap");
            require(entry->clap_version.major == 1, "clap_entry reports CLAP major version 1");
            require(entry->init(clapFile.getFullPathName().toRawUTF8()), "clap_entry->init() succeeds");
            auto* factory = reinterpret_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
            require(factory != nullptr, "clap_entry->get_factory(CLAP_PLUGIN_FACTORY_ID) returns factory");
            const uint32_t pluginCount = factory->get_plugin_count(factory);
            require(pluginCount >= 1, "CLAP factory reports >= 1 plugin");
            const clap_plugin_descriptor_t* desc = factory->get_plugin_descriptor(factory, 0);
            require(desc != nullptr && std::string(desc->id) == "com.mtyas.the-bell-room",
                    "CLAP descriptor ID matches com.mtyas.the-bell-room");
            entry->deinit();
            FreeLibrary(hClap);
        }

        const juce::File vst3Bin = artefactsDir.getChildFile("VST3").getChildFile("The Bell Room.vst3")
                                               .getChildFile("Contents").getChildFile("x86_64-win").getChildFile("The Bell Room.vst3");
        if (vst3Bin.existsAsFile())
        {
            HMODULE hVst3 = LoadLibraryA(vst3Bin.getFullPathName().toRawUTF8());
            require(hVst3 != nullptr, "LoadLibrary succeeds on The Bell Room.vst3");
            auto* factory = reinterpret_cast<void*>(GetProcAddress(hVst3, "GetPluginFactory"));
            require(factory != nullptr, "GetPluginFactory symbol exported in The Bell Room.vst3");
            FreeLibrary(hVst3);
        }
#elif defined(__APPLE__)
        const juce::File exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const juce::File clapBundle = exeDir.getChildFile("BellRoomPlugin_artefacts").getChildFile("Release")
                                            .getChildFile("CLAP").getChildFile("The Bell Room.clap");
        const juce::File clapBin = clapBundle.getChildFile("Contents").getChildFile("MacOS").getChildFile("The Bell Room");
        if (clapBin.existsAsFile())
        {
            void* hClap = dlopen(clapBin.getFullPathName().toRawUTF8(), RTLD_NOW);
            require(hClap != nullptr, "dlopen succeeds on macOS The Bell Room.clap");
            auto* entry = reinterpret_cast<const clap_plugin_entry_t*>(dlsym(hClap, "clap_entry"));
            require(entry != nullptr, "clap_entry symbol exported in macOS The Bell Room.clap");
            require(entry->clap_version.major == 1, "macOS clap_entry reports CLAP major version 1");
            require(entry->init(clapBundle.getFullPathName().toRawUTF8()), "macOS clap_entry->init() succeeds");
            auto* factory = reinterpret_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
            require(factory != nullptr && factory->get_plugin_count(factory) >= 1, "macOS CLAP factory valid");
            const clap_plugin_descriptor_t* desc = factory->get_plugin_descriptor(factory, 0);
            require(desc != nullptr && std::string(desc->id) == "com.mtyas.the-bell-room",
                    "macOS CLAP descriptor ID matches com.mtyas.the-bell-room");
            entry->deinit();
            dlclose(hClap);
        }
#endif
    }

    std::cout << "\nALL BELL ROOM TESTS PASSED!\n";
    return 0;
}
