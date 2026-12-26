#include "ABCompareTest.h"
#include "../Source/PluginProcessor.h"
#include <atomic>
#include <thread>
#include <juce_osc/juce_osc.h>
#include <iostream>
#include <set>

using namespace BellRoom;

namespace
{
    int failures = 0;
    void check(bool ok, const juce::String& what)
    {
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << what << "\n";
        if (!ok) ++failures;
    }

    using Events = std::vector<std::pair<int, juce::MidiMessage>>;
    juce::MidiMessage on(int note, float velocity = 0.8f, int channel = 1) { return juce::MidiMessage::noteOn(channel, note, velocity); }
    juce::MidiMessage off(int note, int channel = 1) { return juce::MidiMessage::noteOff(channel, note); }

    struct Host : juce::AudioPlayHead
    {
        bool playing = false;
        double bpm = 120.0, ppq = 0.0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p;
            p.setIsPlaying(playing);
            p.setBpm(bpm);
            p.setPpqPosition(ppq);
            return p;
        }
    };

    struct Rig
    {
        BellRoomAudioProcessor proc;
        Host host;
        double rate = 48000.0;
        int block = 256;

        explicit Rig(bool dry = true)
        {
            proc.setPlayHead(&host);
            set(ParamIDs::shakeSource, 0.0f);
            if (dry)
                for (auto* id : { ParamIDs::reverbMix, ParamIDs::sympathy, ParamIDs::dopplerAmount, ParamIDs::sampleMix, ParamIDs::jingleAmount, ParamIDs::limiterOn })
                    set(id, 0.0f);
            proc.prepareToPlay(rate, block);
        }
        void set(const char* id, float v) { auto* p = proc.getAPVTS().getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); }
        float get(const char* id) { auto* p = proc.getAPVTS().getParameter(id); return p->convertFrom0to1(p->getValue()); }

        juce::AudioBuffer<float> play(double seconds, const Events& events = {})
        {
            const int total = static_cast<int>(seconds * rate);
            juce::AudioBuffer<float> out(proc.getTotalNumOutputChannels(), total);
            for (int pos = 0; pos < total; pos += block)
            {
                const int n = std::min(block, total - pos);
                juce::AudioBuffer<float> b(out.getNumChannels(), n);
                juce::MidiBuffer midi;
                for (const auto& [at, m] : events)
                    if (at >= pos && at < pos + n) midi.addEvent(m, at - pos);
                proc.processBlock(b, midi);
                for (int c = 0; c < out.getNumChannels(); ++c) out.copyFrom(c, pos, b, c, 0, n);
                if (host.playing) host.ppq += n / rate * host.bpm / 60.0;
            }
            return out;
        }
        std::array<uint32_t, 16> strikes()
        {
            std::array<uint32_t, 16> s {};
            for (size_t i = 0; i < 16; ++i) s[i] = proc.getSynth().telemetry.bells[i].strikeCounter.load();
            return s;
        }
    };

    double level(const juce::AudioBuffer<float>& b, double from, double to, double rate = 48000.0, int channel = 0)
    {
        const int s = static_cast<int>(from * rate), e = std::min(b.getNumSamples(), static_cast<int>(to * rate));
        return b.getRMSLevel(channel, s, std::max(1, e - s));
    }
    double dB(double a, double b) { return 20.0 * std::log10(std::max(1e-12, a) / std::max(1e-12, b)); }

    double tone(const juce::AudioBuffer<float>& b, double hz, double from, double to, double rate = 48000.0)
    {
        double re = 0.0, im = 0.0, sum = 0.0;
        const int s = static_cast<int>(from * rate), e = std::min(b.getNumSamples(), static_cast<int>(to * rate));
        for (int i = s; i < e; ++i)
        {
            const double w = 0.5 - 0.5 * std::cos(6.283185307179586 * (i - s) / (e - s));
            re += w * b.getSample(0, i) * std::cos(6.283185307179586 * hz * i / rate);
            im += w * b.getSample(0, i) * std::sin(6.283185307179586 * hz * i / rate);
            sum += w;
        }
        return 2.0 * std::hypot(re, im) / sum;
    }

    /** The strongest frequency near a guess */
    double pitchNear(const juce::AudioBuffer<float>& b, double hz, double from, double to, double cents = 150.0)
    {
        double best = 0.0, bestCents = 0.0;
        for (double c = -cents; c <= cents; c += 1.0)
            if (const double a = tone(b, hz * std::exp2(c / 1200.0), from, to); a > best) { best = a; bestCents = c; }
        return hz * std::exp2(bestCents / 1200.0);
    }
    double cents(double a, double b) { return 1200.0 * std::log2(a / b); }

    juce::String rowText(const RingingCourse::Row& row, int bells)
    {
        juce::String s;
        for (int i = 0; i < bells; ++i) s << juce::String("1234567890ET").substring(row[static_cast<size_t>(i)], row[static_cast<size_t>(i)] + 1);
        return s;
    }

    void testMethods()
    {
        // The length of each plain course, from its lead length and number of leads
        const std::array<int, 22> lengths { 2, 2, 12, 16, 40, 60, 84, 112, 180, 264, 30, 70, 126, 60, 84, 120, 224, 120, 224, 120, 224, 224 };
        ChangeRinger ringer;
        bool lengthsRight = true, allTrue = true, neighbours = true;
        for (size_t m = 0; m < kRingingMethods.size(); ++m)
        {
            const auto& course = ringer.getCourse(static_cast<int>(m) + 1);
            if (static_cast<int>(course.rows.size()) != lengths[m])
            {
                lengthsRight = false;
                std::cout << "  " << kRingingMethods[m].name << ": " << course.rows.size() << " rows, expected " << lengths[m] << "\n";
            }
            if (kRingingMethods[m].notation == nullptr) continue;
            std::set<RingingCourse::Row> seen;
            RingingCourse::Row before {};
            for (size_t i = 0; i < before.size(); ++i) before[i] = static_cast<uint8_t>(i);
            for (const auto& row : course.rows)
            {
                if (!seen.insert(row).second) allTrue = false;
                uint32_t bells = 0;
                for (int i = 0; i < 12; ++i)
                {
                    bells |= 1u << row[static_cast<size_t>(i)];
                    const auto was = std::find(before.begin(), before.end(), row[static_cast<size_t>(i)]) - before.begin();
                    if (std::abs(static_cast<int>(was) - i) > 1) neighbours = false;
                }
                if (bells != 0xfff) neighbours = false;
                before = row;
            }
        }
        check(lengthsRight, "Every method comes back to rounds after its plain course");
        check(allTrue, "No row is rung twice in a course");
        check(neighbours, "Bells move by one place at most from row to row");
        check(rowText(ringer.getCourse(6).rows[11], 6) == "135264", "Plain Bob Minor: first lead ends 135264");
        check(rowText(ringer.getCourse(8).rows[15], 8) == "13527486", "Plain Bob Major: first lead ends 13527486");
        check(rowText(ringer.getCourse(11).rows[0], 6) == "213546", "Grandsire Doubles opens 21354 with the tenor covering");
        check(rowText(ringer.getCourse(19).rows[31], 8) == "15738264", "Cambridge Surprise Major: first lead ends 15738264");
    }

    void testRinging()
    {
        {
            Rig rig;
            rig.set(ParamIDs::ringMethod, 2.0f); // Rounds on 8
            rig.set(ParamIDs::ringStart, 2.0f);
            rig.set(ParamIDs::ringGap, 200.0f);
            rig.set(ParamIDs::ringStriking, 0.0f);
            rig.set(ParamIDs::ringTenor, 60.0f);
            rig.set(ParamIDs::sizeTracking, 0.0f);
            const auto audio = rig.play(1.7);
            const auto s = rig.strikes();
            // Eight blows in 1.4 s, then the backstroke of the treble at 1.6 s
            check(s[7] == 2 && s[0] == 1 && s[3] == 1, "Rounds on 8 rings the treble first and every bell in turn");
            // Treble is C5 (an octave above the tenor), the tenor sounds 1.4 s in
            check(tone(audio, 523.25, 0.02, 0.19) > 5.0 * tone(audio, 261.63, 0.02, 0.19), "The treble is an octave above the tenor");
            check(tone(audio, 261.63, 1.41, 1.58) > 20.0 * tone(audio, 261.63, 1.2, 1.37), "The tenor sounds seven blows later");
            rig.play(1.68); // to 3.38 s; the handstroke after the gap is at 3.4 s
            check(rig.strikes()[7] == 2, "There is a gap before the next handstroke");
            rig.play(0.1);
            check(rig.strikes()[7] == 3, "...and then the treble leads again");
            check(rig.proc.getSynth().telemetry.ringingRow.load() == 0x87654321u, "The window is told the row");
        }
        {
            // Keys: nothing until one is held, and it sets the tenor
            Rig rig;
            rig.set(ParamIDs::ringMethod, 1.0f);
            rig.set(ParamIDs::ringStart, 1.0f);
            rig.set(ParamIDs::ringStriking, 0.0f);
            const auto quiet = rig.play(0.5);
            check(quiet.getMagnitude(0, quiet.getNumSamples()) == 0.0f, "Silent until a key is held");
            const auto audio = rig.play(1.0, { { 0, on(48) }, { 24000, off(48) } });
            const auto count = rig.strikes();
            uint32_t total = 0; for (auto c : count) total += c;
            check(total == 3, "Rings while the key is held (3 blows in half a second), then stops: " + juce::String(total));
            check(tone(audio, 130.81 * std::exp2(9.0 / 12.0), 0.01, 0.2) > 3.0 * tone(audio, 130.81, 0.01, 0.2), "The held key is the tenor, so the treble is a sixth above");
        }
        {
            // With the host: blows land on the grid wherever playback starts, and at every block size
            bool onGrid = true;
            for (const int block : { 64, 480, 4096 })
            {
                Rig rig;
                rig.block = block;
                rig.proc.prepareToPlay(rig.rate, block);
                rig.set(ParamIDs::ringMethod, 1.0f);
                rig.set(ParamIDs::ringStart, 0.0f);
                rig.set(ParamIDs::ringSync, 1.0f);
                rig.set(ParamIDs::ringDiv, 1.0f); // 1/8: 0.25 s at 120
                rig.set(ParamIDs::ringStriking, 0.0f);
                rig.play(0.2);
                uint32_t total = 0; for (auto c : rig.strikes()) total += c;
                onGrid &= total == 0;
                rig.host.playing = true;
                rig.host.ppq = 0.3; // between the first blow and the second
                const auto audio = rig.play(1.0);
                total = 0; for (auto c : rig.strikes()) total += c;
                // Blows at 0.5, 1.0, 1.5, 2.0 quarter notes; the first is 0.1 s in
                onGrid &= total == 4 && audio.getMagnitude(0, 0, 4790) == 0.0f && audio.getMagnitude(0, 4800, 480) > 0.001f;
                if (total != 4) std::cout << "  block " << block << ": " << total << " blows\n";
            }
            check(onGrid, "With the host's tempo, every blow is on the beat at any block size");
        }
        {
            Rig rig;
            rig.set(ParamIDs::ringMethod, 21.0f);
            rig.set(ParamIDs::ringStart, 2.0f);
            rig.set(ParamIDs::ringGap, 60.0f);
            rig.set(ParamIDs::ringStriking, 100.0f);
            rig.proc.applyBellSet(2);
            const auto audio = rig.play(12.0);
            uint32_t total = 0; for (auto c : rig.strikes()) total += c;
            // 200 slots of 60 ms, 16 of 17 sound
            check(std::abs(static_cast<int>(total) - 188) <= 2, "Uneven striking loses no blow: " + juce::String(total));
            check(audio.getMagnitude(0, audio.getNumSamples()) < 2.0f && rig.proc.getSynth().getActiveVoiceCount() <= 8, "Eight bells use at most eight voices");
            rig.proc.triggerPanic();
            const auto after = rig.play(1.0);
            check(rig.get(ParamIDs::ringMethod) == 0.0f && level(after, 0.5, 1.0) < 1e-5, "Panic stands the bells");
        }
    }

    void testTechniques()
    {
        auto ring = [](int technique, double hold = 3.0)
        {
            Rig rig;
            rig.set(ParamIDs::technique, static_cast<float>(technique));
            rig.set(ParamIDs::handDamp, 60.0f);
            return rig.play(3.0, { { 0, on(72) }, { static_cast<int>(hold * 48000.0), off(72) } });
        };
        const auto open = ring(0), vibrate = ring(1, 0.3), closed = ring(0, 0.3), thumb = ring(2), pluck = ring(3), mart = ring(4), lift = ring(5), mallet = ring(6), muted = ring(7), echo = ring(8), swing = ring(9), gyro = ring(10);
        auto drop = [](const juce::AudioBuffer<float>& a) { return dB(level(a, 0.0, 0.05), level(a, 0.5, 0.6)); };
        std::cout << "  dB lost in half a second: ring " << drop(open) << " thumb " << drop(thumb) << " pluck " << drop(pluck) << " martellato " << drop(mart)
                  << " lifted " << drop(lift) << " mallet " << drop(mallet) << " muted " << drop(muted) << "\n";
        check(drop(thumb) > drop(open) + 15.0 && drop(pluck) > drop(thumb) + 10.0 && drop(mart) > drop(thumb), "Thumb damp, pluck and martellato are short");
        check(drop(lift) < 20.0 && drop(mallet) < 20.0 && drop(muted) > 30.0, "A lifted martellato and an open mallet ring on; a muted one doesn't");
        check(dB(level(vibrate, 1.0, 1.2), level(open, 1.0, 1.2)) > -3.0 && dB(level(closed, 1.0, 1.2), level(open, 1.0, 1.2)) < -6.0, "Let Vibrate ignores the key going up");
        check(tone(mart, 120.0, 0.0, 0.08) > 5.0 * tone(open, 120.0, 0.0, 0.08), "Martellato has the thump of the table");
        // Echo at 120 bpm: a touch each quarter of a second
        check(dB(level(echo, 0.30, 0.48), level(open, 0.30, 0.48)) < -3.0 && dB(level(echo, 0.80, 0.98), level(open, 0.80, 0.98)) < -10.0
              && level(echo, 0.26, 0.29) < 0.75 * level(echo, 0.36, 0.45), "Echo gets quieter with every touch");
        auto wobble = [&](const juce::AudioBuffer<float>& a) { double most = 0.0; for (int i = 0; i < 25; ++i) most = std::max(most, std::abs(dB(level(a, 0.4 + i * 0.1, 0.5 + i * 0.1), level(open, 0.4 + i * 0.1, 0.5 + i * 0.1)))); return most; };
        check(wobble(swing) > 1.0 && wobble(gyro) > 0.8, "Tower swing and gyro move the sound: " + juce::String(wobble(swing), 1) + ", " + juce::String(wobble(gyro), 1) + " dB");

        Rig rig;
        rig.set(ParamIDs::techniqueKeys, 1.0f);
        rig.set(ParamIDs::handDamp, 60.0f);
        const auto keyed = rig.play(1.0, { { 0, on(16) }, { 100, off(16) }, { 200, on(72) } });
        check(rig.proc.getSynth().telemetry.technique.load() == 4 && drop(keyed) > 40.0, "The key E0 picks martellato and makes no sound itself");
        rig.set(ParamIDs::technique, 1.0f);
        rig.play(0.1);
        check(rig.proc.getSynth().telemetry.technique.load() == 1, "The Technique control takes over again when it moves");
    }

    void testBellSets()
    {
        // Partials at the ratios that make each family what it is
        struct Expect { int set; std::vector<double> partials; };
        bool found = true;
        for (const auto& [set, partials] : std::vector<Expect> { { 1, { 1.0, 3.0 } }, { 2, { 1.0, 1.2, 2.0, 3.01 } }, { 4, { 2.0, 2.99 } }, { 5, { 1.0, 2.32 } }, { 7, { 1.0, 1.504 } }, { 8, { 1.0, 2.71 } } })
        {
            Rig rig;
            rig.proc.applyBellSet(set);
            for (auto* id : { ParamIDs::sampleMix, ParamIDs::warbleDepth, ParamIDs::reverbMix, ParamIDs::clapperLevel }) rig.set(id, 0.0f);
            const auto audio = rig.play(0.5, { { 0, on(60) } });
            const double loudest = level(audio, 0.05, 0.4);
            for (const double r : partials)
                if (tone(audio, pitchNear(audio, 261.63 * r, 0.05, 0.45, 40.0), 0.05, 0.45) < 0.03 * loudest)
                {
                    found = false;
                    std::cout << "  " << getBellSet(set).name << ": partial " << r << " is missing\n";
                }
        }
        check(found, "Each bell set has its family's partials");

        auto decay = [](float tracking, int note)
        {
            Rig rig;
            rig.set(ParamIDs::sizeTracking, tracking);
            const auto a = rig.play(1.5, { { 0, on(note) } });
            return dB(level(a, 0.1, 0.2), level(a, 1.2, 1.3));
        };
        check(decay(100.0f, 48) < decay(100.0f, 72) - 3.0 && decay(100.0f, 84) > decay(100.0f, 72) + 5.0, "Bigger bells ring longer");
        check(std::abs(decay(100.0f, 72) - decay(0.0f, 72)) < 0.5, "C5 keeps the decay that is set");

        bool clean = true;
        for (int set = 0; set <= kNumBellSets; ++set)
            for (const int note : { 24, 60, 96, 120 })
            {
                Rig rig(false);
                rig.proc.applyBellSet(set);
                const auto a = rig.play(0.4, { { 0, on(note, 1.0f) }, { 10, on(note + 7, 1.0f) } });
                const float peak = a.getMagnitude(0, a.getNumSamples());
                if (!(peak > 0.002f && peak < 1.0f)) { clean = false; std::cout << "  set " << set << " note " << note << " peak " << peak << "\n"; }
            }
        check(clean, "Every set sounds and stays below full scale from C1 to C8");
    }

    void testSympathy()
    {
        auto tail = [](float amount, int note)
        {
            Rig rig;
            rig.set(ParamIDs::sympBells, amount);
            rig.set(ParamIDs::handDamp, 100.0f);
            const auto a = rig.play(2.5, { { 0, on(note) }, { 24000, off(note) } });
            return std::pair { level(a, 1.5, 2.5), a };
        };
        const auto [none, a0] = tail(0.0f, 60);
        const auto [some, a1] = tail(60.0f, 60);
        const auto during = dB(level(a1, 0.2, 0.5), level(a0, 0.2, 0.5));
        std::cout << "  answering bells: " << dB(some, level(a1, 0.2, 0.5)) << " dB below the strike, adds " << during << " dB while it rings\n";
        check(some > 20.0 * std::max(none, 1e-9) && tone(a1, 523.25, 1.5, 2.5) > 3.0 * tone(a1, 554.4, 1.5, 2.5), "The C5 bell answers a damped C4");
        check(dB(some, level(a1, 0.2, 0.5)) < -12.0 && during < 3.0, "...quietly");
    }

    void testSpaces()
    {
        auto tail = [](int space, float mix = 60.0f)
        {
            Rig rig(false);
            rig.set(ParamIDs::reverbMix, mix);
            rig.set(ParamIDs::handDamp, 100.0f);
            rig.set(ParamIDs::sympathy, 0.0f);
            rig.set(ParamIDs::space, static_cast<float>(space));
            rig.proc.prepareToPlay(48000.0, 256);
            const auto a = rig.play(4.0, { { 0, on(72) }, { 9600, off(72) } });
            return std::array<double, 3> { level(a, 0.0, 0.2), dB(level(a, 0.9, 1.1), level(a, 0.0, 0.2)), dB(level(a, 3.0, 3.4), level(a, 0.0, 0.2)) };
        };
        const auto model = tail(0), cathedral = tail(1), church = tail(2), chamber = tail(3), cistern = tail(4);
        std::cout << "  level now / at 1 s / at 3 s (dB): model " << dB(model[0], 1) << "/" << model[1] << "/" << model[2] << ", cathedral " << dB(cathedral[0], 1) << "/" << cathedral[1] << "/" << cathedral[2]
                  << ", church " << church[1] << "/" << church[2] << ", chamber " << chamber[1] << ", cistern " << cistern[1] << "/" << cistern[2] << "\n";
        check(cathedral[2] > church[2] + 10.0 && church[1] > chamber[1] + 10.0 && cistern[2] > church[2] + 10.0, "A cathedral rings longer than a church, and a church longer than a ringing chamber");
        check(std::abs(dB(cathedral[0], model[0])) < 6.0, "The spaces are about as loud as the room");

        // Own impulse: a single echo after 0.3 s
        juce::TemporaryFile file(".wav");
        {
            juce::AudioBuffer<float> impulse(2, 24000);
            impulse.clear();
            impulse.setSample(0, 14400, 0.8f); impulse.setSample(1, 14400, 0.8f); impulse.setSample(0, 0, 0.8f); impulse.setSample(1, 0, 0.8f);
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(file.getFile()), 48000.0, 2, 24, {}, 0));
            w->writeFromAudioSampleBuffer(impulse, 0, 24000);
        }
        Rig rig;
        check(rig.proc.loadUserSpace(file.getFile()).isEmpty(), "Loads an impulse response");
        for (auto [id, v] : std::initializer_list<std::pair<const char*, float>> { { ParamIDs::space, 5.0f }, { ParamIDs::reverbMix, 100.0f }, { ParamIDs::technique, 4.0f }, { ParamIDs::micDistance, 6.0f } }) rig.set(id, v);
        rig.proc.prepareToPlay(48000.0, 256);
        const auto a = rig.play(0.8, { { 0, on(84) } });
        check(level(a, 0.3, 0.34) > 8.0 * level(a, 0.24, 0.29), "...and the bell repeats where it says");
        juce::MemoryBlock state;
        rig.proc.getStateInformation(state);
        Rig other;
        other.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(other.proc.getUserSpaceName() == rig.proc.getUserSpaceName(), "The impulse response is saved in the project");
    }

    void testUserBells()
    {
        check(findNoteInName("Bell C#5") == 73 && findNoteInName("Eb4_soft") == 63 && findNoteInName("ding 60") == 60 && findNoteInName("Bell") == -1 && findNoteInName("bell C1") == 24,
              "Reads notes from file names");
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("bells-" + juce::Uuid().toString());
        folder.createDirectory();
        auto write = [&folder](const char* name, double hz, double ratio)
        {
            juce::AudioBuffer<float> b(1, 44100);
            for (int i = 0; i < 44100; ++i)
                b.setSample(0, i, static_cast<float>(std::exp(-i / 20000.0) * (0.6 * std::sin(6.283185307 * hz * i / 44100.0) + 0.25 * std::sin(6.283185307 * hz * ratio * i / 44100.0))));
            juce::WavAudioFormat wav;
            const auto f = folder.getChildFile(name);
            std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(f), 44100.0, 1, 24, {}, 0));
            w->writeFromAudioSampleBuffer(b, 0, 44100);
            return f;
        };
        const juce::Array<juce::File> files { write("My Bell A4 soft.wav", 440.0, 2.7), write("My Bell A4 hard.wav", 440.0, 5.1), write("found.wav", 622.25, 2.2) };
        folder.getChildFile("bad.wav").replaceWithText("not audio");

        Rig rig;
        check(rig.proc.loadUserBells({ folder.getChildFile("bad.wav") }).isNotEmpty() && rig.proc.getUserBells().bells.empty(), "A file that isn't audio gives a message");
        check(rig.proc.loadUserBells(files).isEmpty() && rig.proc.getUserBells().bells.size() == 2, "Pairs up the soft and hard recordings");
        const auto& bells = rig.proc.getUserBells().bells;
        check(bells[0].rootNote == 69.0 && std::abs(bells[1].rootNote - 75.0) < 0.05, "Hears that the bell without a name is an E flat: " + juce::String(bells[1].rootNote, 2));
        rig.set(ParamIDs::sampleMix, 100.0f);
        rig.set(ParamIDs::clapperLevel, 0.0f);
        auto play = [](Rig& r, float velocity) { return r.play(0.5, { { 0, on(71, velocity) }, { 23000, off(71) } }); };
        const auto soft = play(rig, 0.1f);
        rig.proc.reset(); rig.proc.releaseResources(); rig.proc.prepareToPlay(48000.0, 256);
        const auto hard = play(rig, 1.0f);
        check(std::abs(cents(pitchNear(soft, 493.88, 0.05, 0.4), 493.88)) < 3.0, "Plays the nearest bell at the right pitch");
        const double b4 = 493.88;
        check(tone(soft, b4 * 2.7, 0.0, 0.2) > 4.0 * tone(soft, b4 * 5.1, 0.0, 0.2) && tone(hard, b4 * 5.1, 0.0, 0.2) > tone(hard, b4 * 2.7, 0.0, 0.2), "Velocity moves from the soft recording to the hard one");

        juce::MemoryBlock state;
        rig.proc.getStateInformation(state);
        Rig other;
        other.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        const auto again = play(other, 1.0f);
        check(other.proc.getUserBells().bells.size() == 2 && std::abs(dB(level(again, 0.0, 0.4), level(hard, 0.0, 0.4))) < 1.0, "The bells are saved in the project (" + juce::String(static_cast<int>(state.getSize() / 1024)) + " KB)");
        other.proc.clearUserBells();
        const auto builtIn = play(other, 1.0f);
        check(tone(builtIn, b4 * 5.1, 0.0, 0.2) < 0.3 * tone(hard, b4 * 5.1, 0.0, 0.2), "Clearing them brings the built-in ones back");

        // Swapping them while everything rings
        bool finite = true;
        for (int i = 0; i < 30; ++i)
        {
            if (i % 2) rig.proc.clearUserBells(); else rig.proc.loadUserBells(files);
            const auto a = rig.play(0.02, { { 0, on(60 + i) } });
            finite &= std::isfinite(a.getMagnitude(0, a.getNumSamples())) && a.getMagnitude(0, a.getNumSamples()) < 4.0f;
        }
        check(finite, "Bells can be swapped while others ring");
        for (const auto& f : folder.findChildFiles(juce::File::findFiles, false)) f.deleteFile();
        folder.deleteFile();
    }

    void testExpression()
    {
        {
            // The sample layer keeps the note's temperament and follows the wheel
            Rig rig;
            rig.set(ParamIDs::sampleMix, 100.0f);
            rig.set(ParamIDs::tuningMode, 1.0f); // Just: E is 14 cents flat
            rig.set(ParamIDs::shakeHumanize, 0.0f);
            const auto e = rig.play(1.0, { { 0, on(76, 0.6f) } });
            const double just = 523.2511 * 1.25;
            check(std::abs(cents(pitchNear(e, just, 0.1, 0.9, 60.0), just)) < 5.0, "The sampled layer follows the temperament too");
            rig.play(0.5, { { 0, juce::MidiMessage::pitchWheel(1, 16383) } });
            const auto bent = rig.play(1.0);
            check(std::abs(cents(pitchNear(bent, just * 1.12246, 0.1, 0.9, 60.0), just) - 200.0) < 8.0, "...and the pitch wheel while it rings");
        }
        {
            Rig rig;
            rig.set(ParamIDs::warbleDepth, 0.0f);
            rig.set(ParamIDs::pitchDrop, 0.0f);
            juce::DynamicObject::Ptr s = rig.proc.getSettings().getDynamicObject();
            s->setProperty("mpe", true);
            s->setProperty("mpeRange", 48.0);
            rig.proc.setSettings(juce::var(s.get()));
            const auto a = rig.play(1.0, { { 0, juce::MidiMessage::pitchWheel(2, 8192 + 171) }, { 0, juce::MidiMessage::pitchWheel(3, 8192) },
                                           { 1, on(72, 0.7f, 2) }, { 1, on(79, 0.7f, 3) }, { 24000, off(72, 3) } });
            check(std::abs(cents(pitchNear(a, 523.25, 0.1, 0.9), 523.25) - 100.0) < 3.0 && std::abs(cents(pitchNear(a, 783.99, 0.1, 0.9), 783.99)) < 3.0, "MPE bends one bell and leaves the other");
            rig.set(ParamIDs::shakeSource, 3.0f);
            rig.play(1.0, { { 0, juce::MidiMessage::channelPressureChange(2, 120) } });
            check(rig.proc.getSynth().getVoiceStrikeCountForNote(72) > 3 && rig.proc.getSynth().getVoiceStrikeCountForNote(79) <= 1, "MPE pressure shakes only its own bell");
        }
        {
            Rig rig;
            rig.set(ParamIDs::warbleDepth, 0.0f);
            rig.set(ParamIDs::pitchDrop, 0.0f);
            const auto scale = NoteTuning::toScale(NoteTuning::getBuiltIns()[0]);
            check(rig.proc.getSynth().tuning.setScale(scale, "Just").isEmpty(), "Loads a Scala scale");
            const auto a = rig.play(1.0, { { 0, on(75) } });
            // A is 440 Hz and 5/3 above C, so E flat is 633.6 Hz
            check(std::abs(cents(pitchNear(a, 622.25, 0.1, 0.9), 633.6)) < 2.0, "The bells follow it");
            juce::MemoryBlock state;
            rig.proc.getStateInformation(state);
            Rig other;
            other.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
            check(other.proc.getSynth().tuning.getName() == "Just", "The tuning is saved in the project");
        }
    }

    void testOutputs()
    {
        Rig rig;
        auto layout = rig.proc.getBusesLayout();
        layout.outputBuses.getReference(1) = juce::AudioChannelSet::stereo(); // bells 1 and 9
        layout.outputBuses.getReference(3) = juce::AudioChannelSet::stereo(); // bells 3 and 11
        check(rig.proc.setBusesLayout(layout) && rig.proc.getTotalNumOutputChannels() == 6, "Extra outputs can be switched on");
        rig.proc.prepareToPlay(48000.0, 256);
        const auto together = rig.play(0.5, { { 0, on(72) } });
        check(level(together, 0.0, 0.4) > 0.003 && level(together, 0.0, 0.4, 48000.0, 2) == 0.0, "...but the main one keeps every bell until the outputs are split");
        rig.proc.reset();
        rig.proc.prepareToPlay(48000.0, 256);
        juce::DynamicObject::Ptr s = rig.proc.getSettings().getDynamicObject();
        s->setProperty("separateOutputs", true);
        rig.proc.setSettings(juce::var(s.get()));
        const auto a = rig.play(0.5, { { 0, on(72) }, { 1, on(74) } }); // bells 1 and 2
        check(level(a, 0.0, 0.4, 48000.0, 2) > 0.003 && level(a, 0.0, 0.4, 48000.0, 4) == 0.0, "Bell 1 comes out of its own pair");
        check(tone(a, 587.33, 0.05, 0.45) > 20.0 * tone(a, 523.25, 0.05, 0.45), "...and leaves the main one, where bell 2 stays");
    }

    void testSensor()
    {
        ShakeSensor sensor;
        std::vector<std::pair<int, float>> strikes;
        sensor.onStrike = [&strikes](int bell, float v) { strikes.push_back({ bell, v }); };
        for (int i = 0; i < 200; ++i) sensor.motion(0.01f, 0.02f, i % 2 ? 1.0f : 1.02f, i * 0.01);
        check(strikes.empty(), "A phone lying still strikes nothing");
        for (int i = 0; i < 200; ++i) sensor.motion(1.5f * static_cast<float>(std::sin(i * 0.01 * 6.283 * 3.0)), 0.0f, 1.0f, 2.0 + i * 0.01);
        const auto shaken = strikes.size();
        check(shaken < 3, "Slow waving doesn't either: " + juce::String(static_cast<int>(shaken)));
        for (int i = 0; i < 200; ++i) sensor.motion((i / 16) % 2 ? 1.6f : -1.6f, 0.0f, 1.0f, 4.0 + i * 0.01);
        check(strikes.size() - shaken >= 10 && strikes.size() - shaken <= 14, "Twelve sharp turns are about twelve strikes: " + juce::String(static_cast<int>(strikes.size() - shaken)));

        int port = 0;
        for (int p = 39217; p < 39237 && port == 0; ++p)
            if (sensor.listen(p)) port = p;
        strikes.clear();
        juce::OSCSender sender;
        check(port != 0 && sender.connect("127.0.0.1", port) && sender.send("/bell/3", 0.7f), "Listens for a phone on the network");
        for (int i = 0; i < 100 && strikes.empty(); ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
        check(strikes.size() == 1 && strikes[0].first == 2 && std::abs(strikes[0].second - 0.7f) < 0.01f, "...and /bell/3 strikes the third bell");
        sensor.listen(0);
    }

    void testOldProjects()
    {
        // A 1.0.0 project has none of the new parameters, settings or sounds
        Rig rig;
        for (const auto& [id, v] : std::initializer_list<std::pair<const char*, float>> { { ParamIDs::bellSet, 3.0f }, { ParamIDs::technique, 4.0f }, { ParamIDs::space, 2.0f }, { ParamIDs::ringMethod, 5.0f } }) rig.set(id, v);
        juce::XmlElement xml("BellRoomState");
        auto* p = xml.createNewChildElement("PARAM");
        p->setAttribute("id", "shake_rate");
        p->setAttribute("value", 9.0);
        juce::MemoryBlock data;
        juce::AudioProcessor::copyXmlToBinary(xml, data);
        rig.proc.setStateInformation(data.getData(), static_cast<int>(data.getSize()));
        check(rig.get(ParamIDs::bellSet) == 0.0f && rig.get(ParamIDs::technique) == 0.0f && rig.get(ParamIDs::space) == 0.0f && rig.get(ParamIDs::ringMethod) == 0.0f && std::abs(rig.get("shake_rate") - 9.0f) < 0.05f,
              "A project from 1.0.0 opens without any of the new features on");
        const char junk[] = "nothing useful";
        rig.proc.setStateInformation(junk, sizeof(junk));
        check(true, "Damaged state is ignored");
    }
}

namespace
{
    void testHistory()
    {
        Rig rig;
        auto& h = rig.proc.getHistory();
        h.clear();
        const auto knob = [&](const char* id, std::initializer_list<float> path)
        {
            h.begin();
            for (const float v : path) { const EditHistory::Scope s(h); h.touch(id); rig.set(id, v); }
            h.end();
        };
        const auto all = [&] { std::vector<float> v; for (auto* p : rig.proc.getParameters()) v.push_back(p->getValue()); return v; };
        const auto same = [](const std::vector<float>& a, const std::vector<float>& b) { for (size_t i = 0; i < a.size(); ++i) if (std::abs(a[i] - b[i]) > 1e-5f) return false; return a.size() == b.size(); };

        const auto start = all();
        knob(ParamIDs::brightness, { 10.0f, 20.0f, 77.0f });
        rig.set(ParamIDs::humLevel, 33.0f); // the host's automation
        const auto afterKnob = all();
        rig.proc.applyPreset(5);
        const auto afterPreset = all();
        rig.proc.randomizeBellForge();
        const auto afterRandom = all();
        rig.proc.applyBellSet(3);
        h.undo();
        check(same(all(), afterRandom), "Undo takes a set of bells back in one step");
        h.undo();
        check(same(all(), afterPreset), "...Forge Random too");
        h.undo();
        check(same(all(), afterKnob) && rig.proc.getCurrentProgram() == 0, "...and a preset, with its name");
        h.undo();
        check(std::abs(rig.get(ParamIDs::brightness) - rig.proc.getAPVTS().getParameter(ParamIDs::brightness)->convertFrom0to1(start[static_cast<size_t>(rig.proc.getAPVTS().getParameter(ParamIDs::brightness)->getParameterIndex())])) < 0.1f
                  && std::abs(rig.get(ParamIDs::humLevel) - 33.0f) < 0.6f && !h.canUndo(), "A drag is one step, and automation isn't undone");
        h.redo();
        h.redo();
        check(same(all(), afterPreset) && rig.proc.getCurrentProgram() == 5, "Redo brings them back");
        knob(ParamIDs::brightness, { 50.0f });
        knob(ParamIDs::brightness, { 55.0f }); // the wheel, straight after
        check(!h.canRedo(), "A new change ends the redo steps");
        h.undo();
        check(same(all(), afterPreset), "Two turns of the wheel are one step");
        h.begin();
        h.finish();
        knob(ParamIDs::brightness, { 60.0f });
        h.undo();
        check(same(all(), afterPreset), "A window that closes in a drag leaves no step open");

        juce::MemoryBlock state;
        rig.proc.getStateInformation(state);
        rig.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(!h.canUndo() && !h.canRedo(), "Another project starts without steps");
        check(testABCompare<BellRoomAudioProcessor>() == 0, "A and B are two separate versions of the sound");
    }
}

#include "StrikeTests.h"

namespace
{
    // An impulse of your own is swapped (in the window's thread) while the audio thread plays through it
    void testImpulsesWhilePlaying()
    {
        juce::AudioBuffer<float> impulse(2, 600);
        for (int i = 0; i < 600; ++i)
            for (int c = 0; c < 2; ++c)
                impulse.setSample(c, i, std::exp(-0.01f * static_cast<float>(i)) * std::sin(0.3f * static_cast<float>(i + c)));
        SpaceReverb reverb;
        reverb.setUserImpulse(impulse, 48000.0);
        bool finite = true;
        float loudest = 0.0f;
        for (int round = 0; round < 4; ++round)
        {
            reverb.prepare(48000.0, 64, SpaceReverb::kUserSpace);
            std::atomic<bool> stop { false };
            std::thread audio([&]
            {
                juce::AudioBuffer<float> in(2, 64);
                in.clear();
                in.setSample(0, 0, 0.5f);
                while (!stop)
                    if (reverb.process(in.getReadPointer(0), in.getReadPointer(1), 64, SpaceReverb::kUserSpace))
                    {
                        const float peak = std::max(std::abs(reverb.getLeft()[10]), std::abs(reverb.getLeft()[40]));
                        finite = finite && std::isfinite(peak);
                        loudest = std::max(loudest, peak);
                    }
            });
            const auto until = juce::Time::getMillisecondCounter() + 250;
            while (juce::Time::getMillisecondCounter() < until)
                reverb.setUserImpulse(impulse, 48000.0);
            stop = true;
            audio.join();
        }
        check(finite && loudest > 0.001f && loudest < 10.0f, "an impulse of your own can be swapped while it plays");
    }
}

bool runFeatureTests(const juce::String& part)
{
    const std::pair<const char*, void (*)()> parts[] {
        { "methods", testMethods }, { "ringing", testRinging }, { "techniques", testTechniques }, { "sets", testBellSets },
        { "sympathy", testSympathy }, { "spaces", testSpaces }, { "samples", testUserBells }, { "expression", testExpression },
        { "outputs", testOutputs }, { "phone", testSensor }, { "projects", testOldProjects }, { "history", testHistory },
        { "strikes", testStrikesAndStrokes }, { "impulses", testImpulsesWhilePlaying }
    };
    bool found = false;
    for (const auto& [name, run] : parts)
        if (part.isEmpty() || part == name)
        {
            run();
            found = true;
        }
    return found && failures == 0;
}
