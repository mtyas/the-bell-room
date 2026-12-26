#pragma once
// Strikers, partials that follow, the tilt, far microphones, the keyboard in the window and strokes as MIDI.
// Uses the rig of FeatureTests.cpp.

namespace
{
    /** Decibels in a band, over a window of time */
    double bandLevel(const juce::AudioBuffer<float>& b, double from, double to, double lowHz, double highHz)
    {
        const int s = static_cast<int>(from * 48000.0), n = static_cast<int>((to - from) * 48000.0);
        double energy = 0.0;
        for (int k = std::max(1, static_cast<int>(lowHz * n / 48000.0)); k < static_cast<int>(highHz * n / 48000.0); ++k)
        {
            double re = 0.0, im = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double w = 0.5 - 0.5 * std::cos(6.283185307179586 * (i + 0.5) / n), a = 6.283185307179586 * k * i / n;
                re += w * b.getSample(0, s + i) * std::cos(a);
                im += w * b.getSample(0, s + i) * std::sin(a);
            }
            energy += re * re + im * im;
        }
        return 10.0 * std::log10(energy / n / n + 1.0e-14);
    }

    void testStrikers()
    {
        auto strike = [](int clapper, float impact, float mix)
        {
            Rig rig;
            rig.set(ParamIDs::sampleMix, mix);
            rig.set(ParamIDs::clapperType, static_cast<float>(clapper));
            rig.set(ParamIDs::clapperLevel, impact);
            return rig.play(0.2, { { 0, on(72) } });
        };
        for (const float mix : { 0.0f, 60.0f })
        {
            for (const int metal : { 0, 1, 4 })
            {
                const double soft = bandLevel(strike(metal, 0.0f, mix), 0.0, 0.012, 3000.0, 16000.0), hard = bandLevel(strike(metal, 100.0f, mix), 0.0, 0.012, 3000.0, 16000.0);
                check(hard > soft + 10.0, juce::String("Impact sharpens the attack of ") + (metal == 0 ? "brass" : metal == 1 ? "steel" : "glass") + " by " + juce::String(hard - soft, 1) + " dB");
            }
            // Each striker leaves its own print in low, middle and high
            std::vector<std::array<double, 4>> prints;
            for (int c = 0; c < 5; ++c)
            {
                const auto b = strike(c, 60.0f, mix);
                prints.push_back({ bandLevel(b, 0.0, 0.02, 100, 700), bandLevel(b, 0.0, 0.02, 700, 2500), bandLevel(b, 0.0, 0.02, 2500, 6000), bandLevel(b, 0.0, 0.02, 6000, 16000) });
            }
            double closest = 1000.0;
            for (size_t a = 0; a < prints.size(); ++a)
                for (size_t b = a + 1; b < prints.size(); ++b)
                {
                    double d = 0.0;
                    for (size_t i = 0; i < 4; ++i) d += std::pow(prints[a][i] - prints[b][i], 2.0);
                    closest = std::min(closest, std::sqrt(d));
                }
            check(closest > 3.0, "The five strikers sound different from each other, recordings at " + juce::String(mix) + " %: at least " + juce::String(closest, 1) + " dB apart");
        }
        // The padded table must not hiss
        auto technique = [](Technique t) { Rig rig; rig.set(ParamIDs::technique, static_cast<float>(t)); return rig.play(0.2, { { 0, on(72) } }); };
        const double plain = bandLevel(technique(Technique::Ring), 0.0, 0.03, 6000.0, 12000.0);
        for (const auto t : { Technique::Martellato, Technique::MartellatoLift, Technique::MutedMallet })
            check(bandLevel(technique(t), 0.0, 0.03, 6000.0, 12000.0) < plain + 3.0, "The padded table adds no hiss, technique " + juce::String(static_cast<int>(t)));
        check(bandLevel(technique(Technique::Martellato), 0.0, 0.03, 60.0, 200.0) > bandLevel(technique(Technique::Ring), 0.0, 0.03, 60.0, 200.0) + 20.0, "But it thuds");
    }

    void testLivePartials()
    {
        for (const bool method : { false, true })
        {
            for (const bool down : { false, true })
            {
                Rig rig, plain;
                for (auto* r : { &rig, &plain })
                {
                    r->set(ParamIDs::warbleDepth, 0.0f);
                    r->set(ParamIDs::partial5, down ? 100.0f : 0.0f);
                    if (method)
                    {
                        r->set(ParamIDs::ringMethod, 2.0f);
                        r->set(ParamIDs::ringStart, 2.0f);
                    }
                    r->play(1.0, method ? Events {} : Events { { 0, on(60) } });
                }
                rig.set(ParamIDs::partial5, down ? 0.0f : 100.0f);
                // Partial 5 of brass: 2.76 times the note. The tenor of the method is C4 too
                const double hz = 261.6256 * 2.76;
                const auto a = rig.play(method ? 2.0 : 0.3), b = plain.play(method ? 2.0 : 0.3);
                const double change = dB(tone(a, hz, 0.05, method ? 1.9 : 0.28), tone(b, hz, 0.05, method ? 1.9 : 0.28));
                check(down ? change < -20.0 : change > 20.0, juce::String("A partial turned ") + (down ? "down" : "up") + (method ? " while a method rings" : " while a bell rings") + " is heard at once: " + juce::String(change, 1) + " dB");
            }
        }
        // No click on the way
        Rig rig;
        rig.set(ParamIDs::warbleDepth, 0.0f);
        rig.play(0.5, { { 0, on(60) } });
        const auto before = rig.play(0.1);
        rig.set(ParamIDs::partial2, 20.0f);
        const auto after = rig.play(0.1);
        auto steepest = [](const juce::AudioBuffer<float>& b) { float m = 0.0f; for (int i = 1; i < b.getNumSamples(); ++i) m = std::max(m, std::abs(b.getSample(0, i) - b.getSample(0, i - 1))); return m; };
        check(steepest(after) < 1.6f * steepest(before), "A partial moves without a click");
    }

    void testTilt()
    {
        auto play = [](float mode, float tilt)
        {
            Rig rig;
            rig.set(ParamIDs::filterMode, mode);
            rig.set(ParamIDs::filterCutoff, mode > 2.5f ? 1000.0f : 20000.0f);
            rig.set(ParamIDs::filterTilt, tilt);
            rig.set(ParamIDs::filterVel, 0.0f);
            rig.set(ParamIDs::saturation, 0.0f);
            return rig.play(0.5, { { 0, on(48) } });
        };
        const auto flat = play(0.0f, 0.0f), none = play(3.0f, 0.0f), bright = play(3.0f, 100.0f), dark = play(3.0f, -100.0f);
        auto low = [](const auto& b) { return tone(b, 130.8128, 0.05, 0.45); };
        auto high = [](const auto& b) { return bandLevel(b, 0.0, 0.1, 9000.0, 15000.0); };
        check(std::abs(dB(low(none), low(flat))) < 0.3 && std::abs(high(none) - high(flat)) < 0.5, "A tilt of 0 changes nothing");
        std::cout << "  tilt: lows " << dB(low(bright), low(flat)) << " / " << dB(low(dark), low(flat)) << " dB, highs " << high(bright) - high(flat) << " / " << high(dark) - high(flat) << " dB\n";
        check(dB(low(bright), low(flat)) < -11.0 && high(bright) - high(flat) > 11.0, "Tilted up, the lows sink and the highs rise by more than 11 dB");
        check(dB(low(dark), low(flat)) > 11.0 && high(dark) - high(flat) < -11.0, "Tilted down, the other way round");

        // A project from version 1.1: the cutoff said how far it leaned
        Rig old;
        old.set(ParamIDs::filterMode, 3.0f);
        old.set(ParamIDs::filterCutoff, 12400.0f);
        juce::MemoryBlock state;
        old.proc.getStateInformation(state);
        auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
        for (auto* child = xml->getFirstChildElement(); child != nullptr;)
        {
            auto* next = child->getNextElement();
            if (child->getStringAttribute("id") == ParamIDs::filterTilt || child->getStringAttribute("id") == ParamIDs::micFar) xml->removeChildElement(child, true);
            child = next;
        }
        juce::AudioProcessor::copyXmlToBinary(*xml, state);
        Rig loaded;
        loaded.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        // Bias 0.6 was +4.08 dB in the highs and -2.05 dB in the lows
        const float span = 2.0f * getTiltDecibels(loaded.get(ParamIDs::filterTilt) * 0.01f, loaded.get(ParamIDs::filterVel) * 0.01f, 0.8f);
        check(std::abs(span - 6.13f) < 0.1f && std::abs(loaded.get(ParamIDs::filterCutoff) - 5622.0f) < 30.0f, "An old project keeps its tilt: " + juce::String(span, 2) + " dB from low to high");
    }

    void testMicrophone()
    {
        auto play = [](float far)
        {
            Rig rig;
            rig.set(ParamIDs::reverbSize, 100.0f);
            rig.set(ParamIDs::reverbMix, 30.0f);
            rig.set(ParamIDs::micDistance, 6.0f);
            rig.set(ParamIDs::micFar, far);
            return rig.play(1.0, { { 0, on(72) } });
        };
        const auto six = play(0.0f), twelve = play(6.0f), wall = play(15.0f);
        check(level(twelve, 0.0, 0.05) < 0.8 * level(six, 0.0, 0.05) && level(wall, 0.0, 0.05) < 0.8 * level(twelve, 0.0, 0.05),
              "The microphones go on beyond 6 m, and the bell with them: " + juce::String(dB(level(twelve, 0.0, 0.05), level(six, 0.0, 0.05)), 1) + " and " + juce::String(dB(level(wall, 0.0, 0.05), level(six, 0.0, 0.05)), 1) + " dB");
        check(std::isfinite(wall.getMagnitude(0, wall.getNumSamples())) && wall.getMagnitude(0, wall.getNumSamples()) < 1.0f, "Even at the far wall of the largest room");
    }

    void testWindowKeys()
    {
        Rig rig;
        rig.set(ParamIDs::ringMethod, 2.0f);
        rig.set(ParamIDs::ringStart, 1.0f);
        rig.set(ParamIDs::ringGap, 200.0f);
        rig.proc.triggerKey(60, 0.8f);
        rig.play(1.05);
        uint32_t ringing = 0, after = 0;
        for (auto c : rig.strikes()) ringing += c;
        rig.proc.triggerKey(60, 0.0f);
        rig.play(0.3);
        for (auto c : rig.strikes()) after += c;
        rig.play(1.0);
        uint32_t later = 0; for (auto c : rig.strikes()) later += c;
        check(ringing >= 5 && later == after, "A key in the window rings the method for as long as it is held: " + juce::String(static_cast<int>(ringing)) + " blows");
        rig.set(ParamIDs::ringMethod, 0.0f);
        rig.proc.triggerKey(64, 0.8f);
        rig.play(0.1);
        check(rig.proc.getSynth().getActiveVoiceCount() > 0, "Without a method it plays its bell");
    }

    struct Struck { double at; int note; float velocity; };
    std::vector<Struck> strikesIn(const juce::MidiMessageSequence& track, double perSecond)
    {
        std::vector<Struck> all;
        for (const auto* e : track)
            if (e->message.isNoteOn()) all.push_back({ e->message.getTimeStamp() / perSecond, e->message.getNoteNumber(), e->message.getFloatVelocity() });
        return all;
    }

    void testStrokesAsMidi()
    {
        // A hard key with velocity shaking: one press, many strokes
        auto shaken = [](Rig& rig)
        {
            rig.set(ParamIDs::shakeSource, 1.0f);
            rig.set(ParamIDs::shakeMaxCount, 8.0f);
        };
        Rig rig;
        shaken(rig);
        auto& recorder = rig.proc.getRecorder();
        recorder.start();
        const auto played = rig.play(2.0, { { 4800, on(76, 0.9f) }, { 72000, off(76) } });
        recorder.stop();
        uint32_t total = 0; for (auto c : rig.strikes()) total += c;
        check(total > 4 && recorder.getNumStrokes() == static_cast<int>(total), "Every stroke of a shake is a note of its own: " + juce::String(recorder.getNumStrokes()));

        const auto file = recorder.createMidiFile();
        juce::MemoryOutputStream stream;
        file.writeTo(stream);
        juce::MemoryInputStream in(stream.getData(), stream.getDataSize(), false);
        juce::MidiFile read;
        check(read.readFrom(in) && read.getNumTracks() == 1, "It is written as a MIDI file");
        const auto& track = *read.getTrack(0);
        const auto notes = strikesIn(track, 1920.0); // 960 ticks, 120 beats a minute
        check(notes.size() == total, "With all of them in it");
        int ons = 0, offs = 0;
        for (const auto* e : track) { ons += e->message.isNoteOn(); offs += e->message.isNoteOff(); }
        check(ons == offs, "Every note ends");

        // Played back it is the same shake, and no more is added to it
        Rig again;
        shaken(again);
        Events events;
        for (const auto* e : track)
            if (e->message.isNoteOnOrOff() || e->message.isController())
                events.push_back({ 4800 + juce::roundToInt(e->message.getTimeStamp() / 1920.0 * 48000.0), e->message });
        const auto replayed = again.play(2.0, events);
        uint32_t second = 0; for (auto c : again.strikes()) second += c;
        check(second == total, "Played back, there are just as many strokes: " + juce::String(static_cast<int>(second)));
        const double difference = std::abs(dB(level(replayed, 0.1, 1.4), level(played, 0.1, 1.4)));
        check(difference < 1.5, "And as loud as they were, within " + juce::String(difference, 2) + " dB");
        again.play(0.2, { { 0, on(76, 0.9f) } });
        again.play(1.5);
        uint32_t third = 0; for (auto c : again.strikes()) third += c;
        check(third > total + 4, "After the take, keys shake again");

        // On the stage: grab, shake, let go
        Rig stage;
        stage.host.playing = true;
        stage.host.ppq = 9.0;
        stage.proc.getRecorder().start();
        stage.proc.triggerGuiNoteOn(2, 76, 0.8f);
        stage.play(0.25);
        for (int i = 0; i < 5; ++i) { stage.proc.triggerGuiShake(2, 76, 0.6f); stage.play(0.12); }
        stage.proc.triggerGuiNoteOff(2, 76);
        stage.play(0.1);
        stage.proc.getRecorder().stop();
        const auto drawn = strikesIn(*stage.proc.getRecorder().createMidiFile().getTrack(0), 960.0);
        check(drawn.size() == 6 && drawn.front().note == 76, "Bells shaken on the stage are recorded: " + juce::String(static_cast<int>(drawn.size())) + " strokes");
        check(!drawn.empty() && std::abs(drawn.front().at - 1.0) < 0.01, "With the host playing, the take starts at its bar (the first stroke is on beat " + juce::String(drawn.front().at + 1.0, 2) + ")");

        // Out of the plugin
        Rig out;
        shaken(out);
        auto countOut = [&out](bool wanted)
        {
            auto settings = out.proc.getSettings();
            settings.getDynamicObject()->setProperty("midiOut", wanted);
            out.proc.setSettings(settings);
            int notes = 0;
            for (int i = 0; i < 300; ++i)
            {
                juce::AudioBuffer<float> b(out.proc.getTotalNumOutputChannels(), 256);
                juce::MidiBuffer midi;
                if (i == 0) midi.addEvent(on(79, 0.9f), 10);
                if (i == 250) midi.addEvent(off(79), 10);
                out.proc.processBlock(b, midi);
                for (const auto m : midi) notes += m.getMessage().isNoteOn();
            }
            return notes;
        };
        check(countOut(false) == 0, "With MIDI out off, no notes leave the plugin");
        check(countOut(true) > 4, "With MIDI out on, every stroke does");
    }

    void testPresetLibrary()
    {
        const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("BellRoomTest", "");
        Rig rig;
        auto& library = rig.proc.getPresetLibrary();
        library.folder = temp.getChildFile("Presets");
        library.favouritesFile = temp.getChildFile("The Bell Room favourites.txt");

        const auto& factory = getFactoryPresets();
        auto entries = library.getEntries();
        check(entries.size() == factory.size() && factory.size() == 78, "The factory presets are there: " + juce::String(static_cast<int>(factory.size())));
        std::set<juce::String> keys;
        bool complete = true, known = true;
        for (const auto& e : entries) { keys.insert(e.key()); complete = complete && e.note.isNotEmpty() && e.name.isNotEmpty() && e.category.isNotEmpty(); }
        check(keys.size() == entries.size() && complete, "Each has a name of its own, a category and a description");
        for (const auto& preset : factory)
            for (const auto& [id, value] : preset.values)
            {
                const auto* p = rig.proc.getAPVTS().getParameter(juce::String(id));
                const bool fits = p != nullptr && value >= p->getNormalisableRange().start - 1.0e-4f && value <= p->getNormalisableRange().end + 1.0e-4f;
                if (!fits) std::cout << "  " << preset.name << ": " << id << " = " << value << "\n";
                known = known && fits;
            }
        check(known, "And every value lies within its control");
        check(rig.proc.getProgramName(14) == "Dark Temple Gong" && rig.proc.getProgramName(23) == "Alpine Cowbells", "The programs of older projects keep their numbers");

        // What a preset brings along goes with it. What the player chose stays
        rig.proc.applyPreset(3);
        rig.set(ParamIDs::ringTenor, 50.0f);
        rig.proc.applyPreset(4);
        check(rig.get(ParamIDs::ringTenor) == 50.0f, "A tenor set by hand stays from preset to preset");
        const auto indexOf = [&](const char* name) { for (size_t i = 0; i < factory.size(); ++i) if (juce::String(factory[i].name) == name) return static_cast<int>(i); return -1; };
        rig.proc.applyPreset(indexOf("Sunday Rounds"));
        const bool rang = rig.get(ParamIDs::ringMethod) == 2.0f;
        rig.proc.applyPreset(indexOf("Great Tenor"));
        const bool deep = rig.get(ParamIDs::baseOctave) == -1.0f && rig.get(ParamIDs::ringMethod) == 0.0f;
        rig.proc.applyPreset(0);
        check(rang && deep && rig.get(ParamIDs::baseOctave) == 0.0f, "The method and the octave of a preset leave with it");

        // Own presets
        rig.set(ParamIDs::filterTilt, -42.0f);
        rig.set(ParamIDs::micFar, 7.5f);
        rig.set(ParamIDs::bellCount, 2.0f);
        const auto id = library.getIdFor("Far: away?", "Mine");
        auto sound = rig.proc.captureSound();
        sound.note = "A \"test\" & more";
        check(library.save(id, sound) && library.exists(id), "A sound is saved, whatever characters are in its name");
        entries = library.getEntries();
        check(entries.size() == factory.size() + 1 && entries.back().own && entries.back().category == "Mine" && entries.back().note == sound.note, "It appears in its category");
        rig.proc.applyPreset(6);
        rig.set(ParamIDs::bellCount, 0.0f);
        check(rig.proc.loadPreset(id) && std::abs(rig.get(ParamIDs::filterTilt) + 42.0f) < 0.1f && std::abs(rig.get(ParamIDs::micFar) - 7.5f) < 0.05f, "It comes back as it was");
        check(rig.get(ParamIDs::bellCount) == 0.0f, "Without touching the stage");
        rig.proc.getHistory().undo();
        const bool undone = rig.proc.getCurrentPresetId() == "6";
        rig.proc.getHistory().redo();
        check(undone && rig.proc.getCurrentPresetId() == id && std::abs(rig.get(ParamIDs::filterTilt) + 42.0f) < 0.1f, "Undo and redo know its name");
        juce::MemoryBlock state;
        rig.proc.getStateInformation(state);
        Rig other;
        other.proc.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        check(other.proc.getCurrentPresetId() == id && other.proc.getCurrentProgram() == 0, "And so does the project");

        library.setFavourite(entries.back().key(), true);
        library.setFavourite(entries[30].key(), true);
        library.addRecent(entries[9].key());
        library.addRecent(entries.back().key());
        const auto renamed = library.rename(id, "Nearer");
        entries = library.getEntries();
        check(renamed.isNotEmpty() && library.getFavourites(entries).contains(renamed) && library.getFavourites(entries).contains("30"), "A renamed preset keeps its star");
        check(library.getRecent(entries)[0] == renamed && library.getRecent(entries)[1] == "9", "The last used ones come first");
        library.save(library.getIdFor("Second", ""), sound);
        check(library.rename(library.getIdFor("Second", ""), "  ").isEmpty() && library.getIdFor(" ../ ", "").isEmpty(), "A name needs letters");
        check(!rig.proc.loadPreset("Gone.bellpreset") && !rig.proc.loadPreset("../../x.bellpreset"), "A preset that is gone changes nothing");
        library.folder.getChildFile("Broken.bellpreset").replaceWithText("<BellRoomPreset><PARAM");
        check(library.getEntries().size() == factory.size() + 2, "A damaged file is left out");
        temp.deleteRecursively();
    }

    void testStrikesAndStrokes()
    {
        testStrikers();
        testLivePartials();
        testTilt();
        testMicrophone();
        testWindowKeys();
        testStrokesAsMidi();
        testPresetLibrary();
    }
}
