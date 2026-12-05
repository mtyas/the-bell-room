#include "BellRoomSynth.h"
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

void BellRoomSynth::startBellNote(int midiNote, float velocity, int explicitBellIdx,
                                  const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    const int bellCount = params.getBellCount();
    const int bellIdx = (explicitBellIdx >= 0) ? (explicitBellIdx % bellCount) : mapMidiNoteToBellIndex(midiNote, bellCount);
    const float freqHz = computeNoteFrequencyHz(midiNote, params.baseOctave, params.tuningMode);

    if (auto* v = allocateVoice(midiNote, params))
    {
        v->startNote(midiNote, freqHz, velocity, bellIdx, ageCounter++, bank, params);
        v->setModWheel(modWheel);
        v->setChannelAftertouch(channelAT);
        v->setPitchBendSemitones(pitchBendSemis);
        if (polyAftertouchMap[midiNote] > 0.0f)
            v->setPolyAftertouch(polyAftertouchMap[midiNote]);
    }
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
        targetVoice->triggerStrike(velocity, bank, params, false);
        auto& tb = telemetry.bells[targetBell];
        tb.strikeCounter.fetch_add(1u, std::memory_order_relaxed);
        tb.lastVelocity.store(velocity, std::memory_order_relaxed);
        tb.shakeEnergy.store(std::min(1.4f, tb.shakeEnergy.load(std::memory_order_relaxed) + 0.65f * velocity), std::memory_order_relaxed);
    }
    else
    {
        startBellNote(midiNote, velocity, targetBell, bank, params);
    }
}

void BellRoomSynth::stopBellNote(int midiNote) noexcept
{
    for (auto& v : voices)
    {
        if (v.isActive() && v.getMidiNote() == midiNote)
            v.stopNote(sustainPedal);
    }
}

void BellRoomSynth::allNotesOff(bool immediate) noexcept
{
    for (auto& v : voices)
    {
        if (immediate)
            v.reset();
        else
            v.stopNote(false);
    }
    if (immediate)
    {
        polyAftertouchMap.fill(0.0f);
        sustainPedal = false;
    }
}

void BellRoomSynth::handleMidiMessage(const juce::MidiMessage& msg, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    if (msg.isNoteOn())
    {
        const int note = msg.getNoteNumber();
        const float vel = msg.getFloatVelocity();
        if (vel <= 0.0f)
        {
            stopBellNote(note);
        }
        else
        {
            const int bellCount = params.getBellCount();
            const int bellIdx = mapMidiNoteToBellIndex(note, bellCount);
            const float freqHz = computeNoteFrequencyHz(note, params.baseOctave, params.tuningMode);
            if (auto* v = allocateVoice(note, params))
            {
                // Adjust effective sample pitch via note + baseOctave inside a helper or pass raw note & shift
                v->startNote(note, freqHz, vel, bellIdx, ageCounter++, bank, params);
                v->setModWheel(modWheel);
                v->setChannelAftertouch(channelAT);
                v->setPitchBendSemitones(pitchBendSemis);
                if (polyAftertouchMap[note] > 0.0f)
                    v->setPolyAftertouch(polyAftertouchMap[note]);

                auto& tb = telemetry.bells[bellIdx];
                tb.strikeCounter.fetch_add(1u, std::memory_order_relaxed);
                tb.held.store(1, std::memory_order_relaxed);
                tb.lastVelocity.store(vel, std::memory_order_relaxed);
                tb.lastMidiNote.store(note, std::memory_order_relaxed);
                tb.shakeEnergy.store(std::min(1.4f, tb.shakeEnergy.load(std::memory_order_relaxed) + 0.65f * vel), std::memory_order_relaxed);
            }
        }
    }
    else if (msg.isNoteOff())
    {
        stopBellNote(msg.getNoteNumber());
    }
    else if (msg.isAftertouch())
    {
        const int note = msg.getNoteNumber();
        const float pressure = static_cast<float>(msg.getAfterTouchValue()) / 127.0f;
        polyAftertouchMap[note] = pressure;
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
        else if (cc == 64) // Sustain Pedal
        {
            const bool down = (val >= 64);
            sustainPedal = down;
            for (auto& v : voices)
            {
                if (v.isActive())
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
        const float norm = (static_cast<float>(msg.getPitchWheelValue()) - 8192.0f) / 8192.0f;
        pitchBendSemis = norm * 2.0f;
        for (auto& v : voices)
        {
            if (v.isActive())
                v.setPitchBendSemitones(pitchBendSemis);
        }
    }
}

void BellRoomSynth::handleGuiEvent(const GuiMidiEvent& ev, const SampleBank& bank, const ParamSnapshot& params) noexcept
{
    if (ev.type == GuiMidiEvent::Panic)
    {
        allNotesOff(true);
        return;
    }

    if (ev.type == GuiMidiEvent::NoteOn)
    {
        const int bellCount = params.getBellCount();
        const int bellIdx = std::clamp(ev.bellIndex, 0, bellCount - 1);
        const float freqHz = computeNoteFrequencyHz(ev.midiNote, params.baseOctave, params.tuningMode);
        if (auto* v = allocateVoice(ev.midiNote, params))
        {
            v->startNote(ev.midiNote, freqHz, ev.velocity, bellIdx, ageCounter++, bank, params);
            v->setModWheel(modWheel);
            v->setChannelAftertouch(channelAT);
            v->setPitchBendSemitones(pitchBendSemis);

            auto& tb = telemetry.bells[bellIdx];
            tb.strikeCounter.fetch_add(1u, std::memory_order_relaxed);
            tb.held.store(1, std::memory_order_relaxed);
            tb.lastVelocity.store(ev.velocity, std::memory_order_relaxed);
            tb.lastMidiNote.store(ev.midiNote, std::memory_order_relaxed);
            tb.shakeEnergy.store(std::min(1.4f, tb.shakeEnergy.load(std::memory_order_relaxed) + 0.65f * ev.velocity), std::memory_order_relaxed);
        }
    }
    else if (ev.type == GuiMidiEvent::ShakeStrike)
    {
        triggerManualShake(ev.bellIndex, ev.midiNote, ev.velocity, bank, params);
    }
    else if (ev.type == GuiMidiEvent::NoteOff)
    {
        stopBellNote(ev.midiNote);
    }
}

void BellRoomSynth::process(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midiMessages,
                            const SampleBank& bank, const ParamSnapshot& params, double hostBpm) noexcept
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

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
    }

    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;

    std::array<uint32_t, 16> blockStrikes {};
    std::array<float, 16>    blockLastVel {};
    std::array<float, 16>    blockEnergy {};
    std::array<uint8_t, 16>  blockHeld {};

    auto renderSlice = [&](int startSample, int sliceLen)
    {
        if (sliceLen <= 0) return;
        for (auto& v : voices)
        {
            if (!v.isActive()) continue;
            uint32_t strikes = 0;
            float lastVel = 0.0f;
            float energy = 0.0f;
            bool held = false;
            v.renderNextBlock(outL + startSample, outR + startSample, sliceLen,
                              bank, params, hostBpm,
                              strikes, lastVel, energy, held);

            const int bIdx = std::clamp(v.getVisualBellIndex(), 0, 15);
            blockStrikes[bIdx] += strikes;
            if (strikes > 0)
                blockLastVel[bIdx] = lastVel;
            blockEnergy[bIdx] = std::max(blockEnergy[bIdx], energy);
            if (held)
                blockHeld[bIdx] = 1;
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
        handleMidiMessage(metadata.getMessage(), bank, params);
    }
    if (cursor < numSamples)
        renderSlice(cursor, numSamples - cursor);

    // 3) Smooth Polyphonic Auto-Headroom Scaling & atomic UI telemetry
    int activeCount = 0;
    for (const auto& v : voices)
        if (v.isActive()) ++activeCount;

    const float targetPolyGain = 1.0f / std::sqrt(1.0f + 0.22f * static_cast<float>(std::max(0, activeCount - 2)));
    const float polySmoothCoeff = 1.0f - static_cast<float>(std::exp(-1.0 / (0.035 * sampleRate)));
    for (int i = 0; i < numSamples; ++i)
    {
        smoothPolyGain += polySmoothCoeff * (targetPolyGain - smoothPolyGain);
        outL[i] *= smoothPolyGain;
        if (outR != outL)
            outR[i] *= smoothPolyGain;
    }

    float maxAT = channelAT;
    for (float p : polyAftertouchMap)
        maxAT = std::max(maxAT, p);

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
