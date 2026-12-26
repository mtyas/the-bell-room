#include "BellRoomSynth.h"
#include "StrokeRecorder.h"
#include <cmath>
#include <algorithm>

namespace BellRoom
{

namespace
{
    // Exact ratios from original music.js
    constexpr std::array<double, 12> kJustRatios {
        1.0, 16.0/15.0, 9.0/8.0, 6.0/5.0, 5.0/4.0, 4.0/3.0,
        45.0/32.0, 3.0/2.0, 8.0/5.0, 5.0/3.0, 9.0/5.0, 15.0/8.0
    };
    constexpr std::array<double, 12> kPythRatios {
        1.0, 256.0/243.0, 9.0/8.0, 32.0/27.0, 81.0/64.0, 4.0/3.0,
        729.0/512.0, 3.0/2.0, 128.0/81.0, 27.0/16.0, 16.0/9.0, 243.0/128.0
    };
    constexpr std::array<double, 12> kSeptimalRatios {
        1.0, 16.0/15.0, 9.0/8.0, 7.0/6.0, 5.0/4.0, 4.0/3.0,
        7.0/5.0, 3.0/2.0, 8.0/5.0, 5.0/3.0, 7.0/4.0, 15.0/8.0
    };
    constexpr std::array<int, 12> kCircleOfFifths {
        0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5
    };
}

BellRoomSynth::BellRoomSynth()
    : voices(kMaxVoices)
{
    polyAftertouchMap.fill(0.0f);
}

void BellRoomSynth::prepare(double newSampleRate) noexcept
{
    sampleRate = std::max(8000.0, newSampleRate);
    for (auto& v : voices)
        v.prepare(sampleRate);
    ringer.prepare(sampleRate);
    answering.prepare(sampleRate);
    reset();
}

void BellRoomSynth::reset() noexcept
{
    for (auto& v : voices)
        v.reset();
    modWheel = 0.0f;
    channelAT = 0.0f;
    sustainPedal = false;
    pitchBendSemis = 0.0f;
    polyAftertouchMap.fill(0.0f);
    mpe.reset();
    heldKeys.reset();
    asWritten = wasPlaying = false;
    strokes.clear();
    ringer.setKeyHeld(false);
    ringer.stop();
    answering.reset();

    for (auto& b : telemetry.bells)
    {
        b.held.store(0, std::memory_order_relaxed);
        b.lastVelocity.store(0.0f, std::memory_order_relaxed);
        b.shakeEnergy.store(0.0f, std::memory_order_relaxed);
    }
    telemetry.modWheel.store(0.0f, std::memory_order_relaxed);
    telemetry.maxPolyAT.store(0.0f, std::memory_order_relaxed);
    telemetry.activeVoices.store(0, std::memory_order_relaxed);
    smoothPolyGain = 1.0f;
}

void BellRoomSynth::pushGuiEvent(const GuiMidiEvent& ev) noexcept
{
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    guiFifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0)
    {
        guiEventBuffer[start1] = ev;
        guiFifo.finishedWrite(1);
    }
}

float BellRoomSynth::computeNoteFrequencyHz(int midiNote, int baseOctave, int tuningMode) noexcept
{
    const int shiftedMidi = std::clamp(midiNote + baseOctave * 12, 12, 127);
    const auto mode = static_cast<TuningMode>(tuningMode);

    if (mode == TuningMode::Equal)
        return static_cast<float>(440.0 * std::pow(2.0, (static_cast<double>(shiftedMidi) - 69.0) / 12.0));

    // Reference C in the note's octave (C4 = 60 -> 261.6256 Hz)
    const int octaveBaseMidi = (shiftedMidi / 12) * 12;
    const int interval = ((shiftedMidi % 12) + 12) % 12;
    const double baseC = 440.0 * std::pow(2.0, (static_cast<double>(octaveBaseMidi) - 69.0) / 12.0);

    if (mode == TuningMode::Just)
        return static_cast<float>(baseC * kJustRatios[interval]);
    if (mode == TuningMode::Pythagorean)
        return static_cast<float>(baseC * kPythRatios[interval]);
    if (mode == TuningMode::Septimal)
        return static_cast<float>(baseC * kSeptimalRatios[interval]);

    // Quarter-comma meantone (5^0.25 fifth)
    const double meantoneFifth = std::pow(5.0, 0.25);
    double r = std::pow(meantoneFifth, kCircleOfFifths[interval]);
    while (r < 1.0) r *= 2.0;
    while (r >= 2.0) r /= 2.0;
    return static_cast<float>(baseC * r);
}

int BellRoomSynth::mapMidiNoteToBellIndex(int midiNote, int bellCount) noexcept
{
    // Map C5.. (72+) directly onto 0..bellCount-1 cleanly, wrapping other octaves chromatically/diatonically
    static constexpr std::array<int, 12> chromaticToDegree {
        0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6
    };
    const int count = std::max(8, bellCount);
    const int pc = ((midiNote % 12) + 12) % 12;
    const int oct = (midiNote / 12) - 6; // C5 (72) -> oct 0
    int idx = chromaticToDegree[pc] + oct * 7;
    if (midiNote == 84 && count >= 8) idx = 7; // C6 hits Bell 8
    idx = ((idx % count) + count) % count;
    return idx;
}

ModalBellVoice* BellRoomSynth::allocateVoice(int midiNote, const ParamSnapshot& params) noexcept
{
    const int limit = std::min(kMaxVoices, params.getVoiceLimit());

    // Prefer free slot inside limit
    for (int i = 0; i < limit; ++i)
    {
        if (!voices[i].isActive())
            return &voices[i];
    }

    // Steal oldest voice matching same MIDI note first, else oldest overall
    ModalBellVoice* oldestSame = nullptr;
    ModalBellVoice* oldestAny = &voices[0];
    for (int i = 0; i < limit; ++i)
    {
        if (voices[i].getMidiNote() == midiNote)
        {
            if (oldestSame == nullptr || voices[i].getAge() < oldestSame->getAge())
                oldestSame = &voices[i];
        }
        if (voices[i].getAge() < oldestAny->getAge())
            oldestAny = &voices[i];
    }
    return (oldestSame != nullptr) ? oldestSame : oldestAny;
}

float BellRoomSynth::getNoteFrequency(int midiNote, const ParamSnapshot& params) const noexcept
{
    // A tuning file or MTS-ESP takes the place of the built-in temperaments
    if (tuning.isActive())
        return static_cast<float>(tuning.getFrequency(static_cast<float>(midiNote + params.baseOctave * 12)));
    return computeNoteFrequencyHz(midiNote, params.baseOctave, params.tuningMode);
}

void BellRoomSynth::updateBend(ModalBellVoice& v) noexcept
{
    v.setPitchBendSemitones(pitchBendSemis + (v.getChannel() > 0 ? mpe.get(v.getChannel()).bendSemitones : 0.0f));
}

void BellRoomSynth::showStrike(int bellIdx, int midiNote, float velocity) noexcept
{
    auto& tb = telemetry.bells[static_cast<size_t>(std::clamp(bellIdx, 0, 15))];
    tb.strikeCounter.fetch_add(1u, std::memory_order_relaxed);
    tb.lastVelocity.store(velocity, std::memory_order_relaxed);
    tb.lastMidiNote.store(midiNote, std::memory_order_relaxed);
    tb.shakeEnergy.store(std::min(1.4f, tb.shakeEnergy.load(std::memory_order_relaxed) + 0.65f * velocity), std::memory_order_relaxed);
}

void BellRoomSynth::startBellNote(int midiNote, float velocity, int bellIdx, int channel,
                                  const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    if (tuning.isActive() && !tuning.isNoteUsed(midiNote))
        return; // a key that the tuning leaves silent

    strokes.strike(eventAt, midiNote, velocity);
    if (asWritten)
    {
        // The next stroke of a written shake falls on the bell that still rings, as it did when it was played
        for (auto& v : voices)
        {
            if (v.isActive() && v.isAsWritten() && v.getMidiNote() == midiNote && v.getChannel() == channel && v.ringsFreely())
            {
                v.strikeAgain(velocity, static_cast<uint32_t>(ageCounter++), bank, v.shape(params));
                showStrike(bellIdx, midiNote, velocity);
                return;
            }
        }
    }

    if (auto* v = allocateVoice(midiNote, params))
    {
        v->startNote(midiNote, getNoteFrequency(midiNote, params), velocity, bellIdx, ageCounter++, bank, params,
                     static_cast<Technique>(technique), false, asWritten);
        v->setChannel(channel);
        v->setModWheel(modWheel);
        v->setChannelAftertouch(channelAT);
        updateBend(*v);
        if (channel > 0 && mpe.get(channel).pressure > 0.0f)
            v->setPolyAftertouch(mpe.get(channel).pressure);
        else if (polyAftertouchMap[static_cast<size_t>(midiNote)] > 0.0f)
            v->setPolyAftertouch(polyAftertouchMap[static_cast<size_t>(midiNote)]);

        showStrike(bellIdx, midiNote, velocity);
        telemetry.bells[static_cast<size_t>(std::clamp(bellIdx, 0, 15))].held.store(1, std::memory_order_relaxed);
        telemetry.lastBell.store(bellIdx, std::memory_order_relaxed);
    }
}

void BellRoomSynth::ringBell(const ChangeRinger::Blow& blow, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    // The bells form a major scale down to the tenor
    static constexpr std::array<int, RingingCourse::kMaxBells> scale { 0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19 };
    const int fromTenor = blow.bells - 1 - blow.bell;
    const int note = std::clamp(ringingTenor + scale[static_cast<size_t>(fromTenor)], 0, 127);
    const int bellIdx = fromTenor % params.getBellCount();
    const float velocity = blow.handstroke ? 0.80f : 0.74f;
    strokes.strike(eventAt, note, velocity, true);

    // The next blow falls on the bell while it still rings
    for (auto& v : voices)
    {
        if (v.isActive() && v.isRungByMethod() && v.getMidiNote() == note)
        {
            v.triggerStrike(velocity, bank, v.shape(params), false);
            showStrike(bellIdx, note, velocity);
            return;
        }
    }
    if (auto* v = allocateVoice(note, params))
    {
        v->startNote(note, getNoteFrequency(note, params), velocity, bellIdx, ageCounter++, bank, params, Technique::Ring, true);
        v->letGo();
        updateBend(*v);
        showStrike(bellIdx, note, velocity);
    }
}

int BellRoomSynth::getLowestHeldKey() const noexcept
{
    for (size_t i = 0; i < heldKeys.size(); ++i)
        if (heldKeys[i])
            return static_cast<int>(i);
    return -1;
}

void BellRoomSynth::triggerManualShake(int bellIdx, int midiNote, float velocity,
                                       const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    const int bellCount = params.getBellCount();
    const int targetBell = std::clamp(bellIdx, 0, bellCount - 1);
    ModalBellVoice* targetVoice = nullptr;
    for (auto& v : voices)
    {
        if (v.isActive() && v.getVisualBellIndex() == targetBell)
        {
            if (targetVoice == nullptr || v.getAge() > targetVoice->getAge())
                targetVoice = &v;
        }
    }

    if (targetVoice != nullptr)
    {
        targetVoice->triggerStrike(velocity, bank, targetVoice->shape(params), false);
        strokes.strike(eventAt, targetVoice->getMidiNote(), velocity, !targetVoice->isHeld());
        showStrike(targetBell, targetVoice->getMidiNote(), velocity);
    }
    else
    {
        startBellNote(midiNote, velocity, targetBell, 0, bank, params);
    }
}

void BellRoomSynth::stopBellNote(int midiNote, int channel) noexcept
{
    for (auto& v : voices)
    {
        if (v.isActive() && !v.isRungByMethod() && v.getMidiNote() == midiNote && v.getChannel() == channel)
            v.stopNote(sustainPedal);
    }
}

void BellRoomSynth::allNotesOff(bool immediate) noexcept
{
    for (auto& v : voices)
    {
        if (immediate)
            v.reset();
        else if (!v.isRungByMethod())
            v.stopNote(false);
    }
    heldKeys.reset();
    ringer.setKeyHeld(false);
    if (immediate)
    {
        polyAftertouchMap.fill(0.0f);
        sustainPedal = false;
        ringer.stop();
        answering.reset();
        asWritten = false;
        panicked = true;
    }
}

void BellRoomSynth::logReleases() noexcept
{
    for (auto& v : voices)
    {
        if (!v.takeRelease())
            continue;
        bool stillHeld = false;
        for (const auto& other : voices)
            stillHeld = stillHeld || (other.isActive() && other.isHeld() && other.getMidiNote() == v.getMidiNote());
        if (!stillHeld)
            strokes.release(eventAt, v.getMidiNote());
    }
}

void BellRoomSynth::pressKey(int note, float velocity, int channel, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    if (keysRingMethod(params))
    {
        // Keys ring the whole band: the lowest one held is the tenor
        heldKeys.set(static_cast<size_t>(note));
        ringingTenor = getLowestHeldKey();
        ringer.setKeyHeld(true);
    }
    else
    {
        startBellNote(note, velocity, mapMidiNoteToBellIndex(note, params.getBellCount()), channel, bank, params);
    }
}

void BellRoomSynth::releaseKey(int note, int channel) noexcept
{
    if (heldKeys[static_cast<size_t>(note)])
    {
        heldKeys.reset(static_cast<size_t>(note));
        if (heldKeys.any())
            ringingTenor = getLowestHeldKey();
        else
            ringer.setKeyHeld(false);
    }
    stopBellNote(note, channel);
}

void BellRoomSynth::handleMidiMessage(const juce::MidiMessage& msg, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    if (mpe.handle(msg))
    {
        const int channel = msg.getChannel();
        for (auto& v : voices)
        {
            if (!v.isActive() || v.getChannel() != channel)
                continue;
            if (msg.isPitchWheel())
                updateBend(v);
            else if (msg.isChannelPressure())
                v.setPolyAftertouch(mpe.get(channel).pressure);
        }
        return;
    }

    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();
        if (params.techniqueKeys && note >= kFirstTechniqueKey && note < kFirstTechniqueKey + kNumTechniques)
        {
            technique = note - kFirstTechniqueKey;
        }
        else
        {
            pressKey(note, msg.getFloatVelocity(), mpe.noteChannel(msg), bank, params);
        }
    }
    else if (msg.isNoteOff())
    {
        releaseKey(msg.getNoteNumber(), mpe.noteChannel(msg));
    }
    else if (msg.isAftertouch())
    {
        const int note = msg.getNoteNumber();
        const float pressure = static_cast<float>(msg.getAfterTouchValue()) / 127.0f;
        polyAftertouchMap[static_cast<size_t>(note)] = pressure;
        for (auto& v : voices)
        {
            if (v.isActive() && v.getMidiNote() == note)
                v.setPolyAftertouch(pressure);
        }
    }
    else if (msg.isChannelPressure())
    {
        channelAT = static_cast<float>(msg.getChannelPressureValue()) / 127.0f;
        for (auto& v : voices)
        {
            if (v.isActive())
                v.setChannelAftertouch(channelAT);
        }
    }
    else if (msg.isController())
    {
        const int cc = msg.getControllerNumber();
        const int val = msg.getControllerValue();
        if (cc == 1) // Mod Wheel
        {
            modWheel = static_cast<float>(val) / 127.0f;
            for (auto& v : voices)
            {
                if (v.isActive())
                    v.setModWheel(modWheel);
            }
        }
        else if (cc == kAsWrittenController)
        {
            asWritten = val >= 64;
        }
        else if (cc == 121) // Reset All Controllers
        {
            asWritten = false;
        }
        else if (cc == 64) // Sustain Pedal
        {
            const bool down = (val >= 64);
            sustainPedal = down;
            for (auto& v : voices)
            {
                if (v.isActive() && !v.isRungByMethod())
                    v.setSustain(down);
            }
        }
        else if (cc == 120) // All Sound Off
        {
            allNotesOff(true);
        }
        else if (cc == 123) // All Notes Off
        {
            allNotesOff(false);
        }
    }
    else if (msg.isPitchWheel())
    {
        pitchBendSemis = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f * bendRange.load(std::memory_order_relaxed);
        for (auto& v : voices)
        {
            if (v.isActive())
                updateBend(v);
        }
    }
}

void BellRoomSynth::handleGuiEvent(const GuiMidiEvent& ev, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    switch (ev.type)
    {
        case GuiMidiEvent::Panic:       allNotesOff(true); break;
        case GuiMidiEvent::NoteOn:      startBellNote(ev.midiNote, ev.velocity, std::clamp(ev.bellIndex, 0, params.getBellCount() - 1), 0, bank, params); break;
        case GuiMidiEvent::ShakeStrike: triggerManualShake(ev.bellIndex, ev.midiNote, ev.velocity, bank, params); break;
        case GuiMidiEvent::NoteOff:     stopBellNote(ev.midiNote, 0); break;
        case GuiMidiEvent::KeyOn:       pressKey(std::clamp(ev.midiNote, 0, 127), ev.velocity, 0, bank, params); break;
        case GuiMidiEvent::KeyOff:      releaseKey(std::clamp(ev.midiNote, 0, 127), 0); break;
        default: break;
    }
}

void BellRoomSynth::process(const BellOutputs& outputs, int numSamples, const juce::MidiBuffer& midiMessages,
                            const SampleBank& bank, const ParamSnapshot& params, const HostClock& clock) noexcept
{
    if (numSamples <= 0)
        return;

    tuning.update();
    mpe.configure(mpeEnabled.load(std::memory_order_relaxed), mpeBendRange.load(std::memory_order_relaxed), bendRange.load(std::memory_order_relaxed));
    if (params.technique != lastTechniqueParam || !params.techniqueKeys)
        technique = lastTechniqueParam = params.technique;
    if (!keysRingMethod(params))
    {
        heldKeys.reset();
        ringingTenor = params.ringTenor;
        ringer.setKeyHeld(false);
    }
    strokes.clear();
    eventAt = 0;
    if (wasPlaying && !clock.playing)
        asWritten = false; // the controller at the end of the take may never have been reached
    wasPlaying = clock.playing;
    ringer.beginBlock(params, clock.bpm, clock.playing, clock.hasPosition, clock.quarterNotes);

    // 1) Drain GUI events from lock-free FIFO
    const int pendingGui = guiFifo.getNumReady();
    if (pendingGui > 0)
    {
        int s1 = 0, n1 = 0, s2 = 0, n2 = 0;
        guiFifo.prepareToRead(pendingGui, s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i)
            handleGuiEvent(guiEventBuffer[s1 + i], bank, params);
        for (int i = 0; i < n2; ++i)
            handleGuiEvent(guiEventBuffer[s2 + i], bank, params);
        guiFifo.finishedRead(n1 + n2);
        logReleases();
    }

    std::array<uint32_t, 16> blockStrikes {};
    std::array<float, 16>    blockLastVel {};
    std::array<float, 16>    blockEnergy {};
    std::array<uint8_t, 16>  blockHeld {};
    uint32_t ringingBells = 0;

    auto renderVoices = [&](int startSample, int sliceLen)
    {
        if (sliceLen <= 0) return;
        for (auto& v : voices)
        {
            if (!v.isActive()) continue;
            uint32_t strikes = 0;
            float lastVel = 0.0f;
            float energy = 0.0f;
            bool held = false;
            const int bIdx = std::clamp(v.getVisualBellIndex(), 0, 15);

            // A bell whose own output is switched on leaves the main one
            const auto pair = static_cast<size_t>(1 + bIdx % BellOutputs::kExtraPairs);
            const size_t out = outputs.left[pair] != nullptr ? pair : 0;
            v.renderNextBlock(outputs.left[out] + startSample, outputs.right[out] + startSample, sliceLen,
                              bank, params, clock.bpm,
                              strikes, lastVel, energy, held, strokes, startSample);

            ringingBells |= 1u << bIdx;
            blockStrikes[bIdx] += strikes;
            if (strikes > 0)
                blockLastVel[bIdx] = lastVel;
            blockEnergy[bIdx] = std::max(blockEnergy[bIdx], energy);
            if (held)
                blockHeld[bIdx] = 1;
        }
    };

    auto renderSlice = [&](int startSample, int sliceLen)
    {
        while (sliceLen > 0)
        {
            ChangeRinger::Blow blow;
            const int length = ringer.advance(sliceLen, blow);
            renderVoices(startSample, length);
            eventAt = startSample + length;
            if (blow.sounds)
                ringBell(blow, bank, params);
            startSample += length;
            sliceLen -= length;
        }
    };

    // 2) Sample-accurate MIDI traversal
    int cursor = 0;
    for (const auto metadata : midiMessages)
    {
        const int eventPos = std::clamp(metadata.samplePosition, 0, numSamples);
        if (eventPos > cursor)
        {
            renderSlice(cursor, eventPos - cursor);
            cursor = eventPos;
        }
        eventAt = eventPos;
        handleMidiMessage(metadata.getMessage(), bank, params);
        logReleases();
    }
    if (cursor < numSamples)
        renderSlice(cursor, numSamples - cursor);

    // 3) Smooth Polyphonic Auto-Headroom Scaling & atomic UI telemetry
    int activeCount = 0;
    for (const auto& v : voices)
        if (v.isActive()) ++activeCount;

    const float targetPolyGain = 1.0f / std::sqrt(1.0f + 0.22f * static_cast<float>(std::max(0, activeCount - 2)));
    const float polySmoothCoeff = 1.0f - static_cast<float>(std::exp(-1.0 / (0.035 * sampleRate)));
    float gain = smoothPolyGain;
    for (size_t pair = 0; pair < outputs.left.size(); ++pair)
    {
        float* l = outputs.left[pair];
        float* r = outputs.right[pair];
        if (l == nullptr)
            continue;
        gain = smoothPolyGain;
        for (int i = 0; i < numSamples; ++i)
        {
            gain += polySmoothCoeff * (targetPolyGain - gain);
            l[i] *= gain;
            if (r != l)
                r[i] *= gain;
        }
    }
    smoothPolyGain = gain;

    // 4) The bells that weren't struck answer the ones that were
    if (params.sympBells > 0.0f)
    {
        static constexpr std::array<int, SympatheticBells::kBells> tableNotes { 72, 74, 76, 77, 79, 81, 83, 84, 86, 88, 89, 91, 93, 95, 96, 98 };
        for (int b = 0; b < SympatheticBells::kBells; ++b)
            answering.setBell(b, getNoteFrequency(tableNotes[static_cast<size_t>(b)], params));
    }
    answering.process(outputs.left[0], outputs.right[0], numSamples, params.sympBells, params.getBellCount(), ringingBells);

    float maxAT = channelAT;
    for (float p : polyAftertouchMap)
        maxAT = std::max(maxAT, p);
    if (mpe.isEnabled())
        for (int c = 2; c <= 16; ++c)
            maxAT = std::max(maxAT, mpe.get(c).pressure);

    for (int i = 0; i < 16; ++i)
    {
        auto& tb = telemetry.bells[i];
        if (blockStrikes[i] > 0)
        {
            tb.strikeCounter.fetch_add(blockStrikes[i], std::memory_order_relaxed);
            tb.lastVelocity.store(blockLastVel[i], std::memory_order_relaxed);
        }
        tb.held.store(blockHeld[i], std::memory_order_relaxed);
        tb.shakeEnergy.store(blockEnergy[i], std::memory_order_relaxed);
    }

    telemetry.modWheel.store(modWheel, std::memory_order_relaxed);
    telemetry.maxPolyAT.store(maxAT, std::memory_order_relaxed);
    telemetry.activeVoices.store(activeCount, std::memory_order_relaxed);
    telemetry.asWritten.store(asWritten, std::memory_order_relaxed);
    telemetry.technique.store(technique, std::memory_order_relaxed);
    telemetry.ringingRow.store(ringer.getRow(), std::memory_order_relaxed);
    telemetry.ringingRowNumber.store(ringer.getRowNumber(), std::memory_order_relaxed);
}

int BellRoomSynth::getActiveVoiceCount() const noexcept
{
    int count = 0;
    for (const auto& v : voices)
        if (v.isActive()) ++count;
    return count;
}

int BellRoomSynth::getVoiceStrikeCountForNote(int midiNote) const noexcept
{
    int total = 0;
    for (const auto& v : voices)
        if (v.getMidiNote() == midiNote)
            total += v.getTotalStrikes();
    return total;
}

} // namespace BellRoom
