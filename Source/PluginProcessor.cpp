#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace BellRoom
{

BellRoomAudioProcessor::BellRoomAudioProcessor()
    : AudioProcessor([]
      {
          auto buses = BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true);
          for (int i = 1; i <= BellOutputs::kExtraPairs; ++i)
              buses = buses.withOutput("Bell " + juce::String(i) + " + " + juce::String(i + 8), juce::AudioChannelSet::stereo(), false);
          return buses;
      }()),
      apvts(*this, nullptr, "BellRoomState", createParameterLayout())
{
    paramPointers.bind(apvts);
    sensor.onStrike = [this](int bell, float velocity)
    {
        static constexpr std::array<int, 16> notes { 72, 74, 76, 77, 79, 81, 83, 84, 86, 88, 89, 91, 93, 95, 96, 98 };
        if (bell < 0)
            bell = synth.telemetry.lastBell.load(std::memory_order_relaxed);
        bell = std::clamp(bell, 0, 15);
        triggerGuiShake(bell, notes[static_cast<size_t>(bell)], velocity);
    };
    history.getProgram = [this] { return currentProgram.load(std::memory_order_relaxed); };
    history.setProgram = [this](int index) { currentProgram.store(index, std::memory_order_relaxed); };
    startTimerHz(12);
}

void BellRoomAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.prepare(sampleRate);
    recorder.prepare(sampleRate);
    roomReverb.prepare(sampleRate);
    spaceReverb.prepare(sampleRate, samplesPerBlock, paramPointers.read().space);
}

void BellRoomAudioProcessor::releaseResources()
{
    synth.reset();
    roomReverb.reset();
}

bool BellRoomAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    for (int i = 1; i < layouts.outputBuses.size(); ++i)
        if (!layouts.outputBuses.getReference(i).isDisabled() && layouts.outputBuses.getReference(i) != juce::AudioChannelSet::stereo())
            return false;
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void BellRoomAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
    {
        midiMessages.clear();
        return;
    }

    HostClock clock;
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto bpm = pos->getBpm())
                clock.bpm = *bpm;
            clock.playing = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition())
            {
                clock.hasPosition = true;
                clock.quarterNotes = *ppq;
                clock.barStart = pos->getPpqPositionOfLastBarStart().orFallback(std::floor(*ppq / 4.0) * 4.0);
            }
        }
    }

    const ParamSnapshot params = paramPointers.read();
    if (userBellHandoff.update())
    {
        synth.dropSamples();
        sampleBank.setUserBells(userBellHandoff.get());
    }

    BellOutputs outputs;
    for (int i = 0; i <= BellOutputs::kExtraPairs && i < getBusCount(false); ++i)
    {
        if (i > 0 && (!separateOutputs.load(std::memory_order_relaxed) || !getBus(false, i)->isEnabled()))
            continue;
        auto pair = getBusBuffer(buffer, false, i);
        if (pair.getNumChannels() == 0)
            continue;
        outputs.left[static_cast<size_t>(i)] = pair.getWritePointer(0);
        outputs.right[static_cast<size_t>(i)] = pair.getWritePointer(pair.getNumChannels() > 1 ? 1 : 0);
    }
    float* left = outputs.left[0];
    float* right = outputs.right[0];
    if (left == nullptr)
    {
        midiMessages.clear();
        return;
    }

    synth.process(outputs, numSamples, midiMessages, sampleBank, params, clock);

    // The notes that came in stay here. Out go the strokes that sounded, if they are wanted
    midiMessages.clear();
    recorder.process(synth.getStrokes(), numSamples, { clock.bpm, clock.playing && clock.hasPosition, clock.quarterNotes, clock.barStart },
                     sendsMidi.load(std::memory_order_relaxed) ? &midiMessages : nullptr);
    if (synth.takePanic())
        roomReverb.reset();

    for (int start = 0; start < numSamples;)
    {
        const int length = std::min(numSamples - start, spaceReverb.getMaxBlock());
        const bool convolved = spaceReverb.process(left + start, right + start, length, params.space);
        roomReverb.processBlock(left + start, right + start, length, params,
                                convolved ? spaceReverb.getLeft() : nullptr, convolved ? spaceReverb.getRight() : nullptr);
        start += length;
    }

    float peakL = 0.0f;
    float peakR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        peakL = std::max(peakL, std::abs(left[i]));
        peakR = std::max(peakR, std::abs(right[i]));
    }
    // The window takes the highest peak since it last looked
    auto raise = [](std::atomic<float>& shown, float peak) { if (peak > shown.load(std::memory_order_relaxed)) shown.store(peak, std::memory_order_relaxed); };
    raise(synth.telemetry.peakL, peakL);
    raise(synth.telemetry.peakR, peakR);
    synth.telemetry.bpm.store(static_cast<float>(clock.bpm), std::memory_order_relaxed);
}

int BellRoomAudioProcessor::getNumPrograms()
{
    return static_cast<int>(getFactoryPresets().size());
}

int BellRoomAudioProcessor::getCurrentProgram()
{
    // The host only knows the factory presets
    const int program = currentProgram.load(std::memory_order_relaxed);
    return program < getNumPrograms() ? program : 0;
}

void BellRoomAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

juce::String BellRoomAudioProcessor::getCurrentPresetId() const
{
    const int program = currentProgram.load(std::memory_order_relaxed), factory = static_cast<int>(getFactoryPresets().size());
    const juce::ScopedLock lock(ownIdLock);
    return program < factory ? juce::String(program) : ownIds[program - factory];
}

void BellRoomAudioProcessor::nameCurrentPreset(const juce::String& id)
{
    if (!PresetLibrary::isOwn(id))
    {
        currentProgram.store(std::clamp(id.getIntValue(), 0, getNumPrograms() - 1), std::memory_order_relaxed);
        return;
    }
    const juce::ScopedLock lock(ownIdLock);
    ownIds.addIfNotAlreadyThere(id);
    currentProgram.store(getNumPrograms() + ownIds.indexOf(id), std::memory_order_relaxed);
}

const juce::String BellRoomAudioProcessor::getProgramName(int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return "Default";
}

void BellRoomAudioProcessor::setParamPlainValue(const char* paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        const float norm = param->convertTo0to1(plainValue);
        const EditHistory::Scope step(history);
        history.touch(paramID);
        param->beginChangeGesture();
        param->setValueNotifyingHost(norm);
        param->endChangeGesture();
    }
}

namespace
{
    /** The player's stage, which no preset touches */
    bool belongsToStage(const juce::String& id)
    {
        return id == ParamIDs::bellCount || id == ParamIDs::lighting || id == ParamIDs::voiceLimit
               || id == ParamIDs::tuningMode || id == ParamIDs::techniqueKeys;
    }
    /** Left alone by presets that say nothing about it */
    bool isOptional(const juce::String& id) { return id == ParamIDs::baseOctave || id.startsWith("ring_"); }
}

void BellRoomAudioProcessor::applyPreset(int index)
{
    const auto& presets = getFactoryPresets();
    std::map<juce::String, float> values;
    index = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
    for (const auto& [id, value] : presets[static_cast<size_t>(index)].values)
        values[id] = value;

    const EditHistory::Scope step(history);
    applyValues(values);
    currentProgram.store(index, std::memory_order_relaxed);
}

bool BellRoomAudioProcessor::loadPreset(const juce::String& id)
{
    if (!PresetLibrary::isOwn(id))
    {
        applyPreset(id.getIntValue());
        return true;
    }
    const auto sound = library.read(id);
    if (!sound)
        return false;
    const EditHistory::Scope step(history);
    applyValues(sound->values);
    nameCurrentPreset(id);
    return true;
}

PresetLibrary::Sound BellRoomAudioProcessor::captureSound() const
{
    PresetLibrary::Sound sound;
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
            if (!belongsToStage(ranged->paramID))
                sound.values[ranged->paramID] = ranged->convertFrom0to1(ranged->getValue());
    return sound;
}

void BellRoomAudioProcessor::applyValues(const std::map<juce::String, float>& values)
{
    const EditHistory::Scope step(history);

    // What the last preset brought along (a ringing method, an octave) goes with it. What the player set stays
    const int last = currentProgram.load(std::memory_order_relaxed);
    const auto& presets = getFactoryPresets();
    const bool lastWasOwn = last >= static_cast<int>(presets.size());
    auto broughtByLast = [&](const juce::String& id) { return lastWasOwn || presets[static_cast<size_t>(last)].values.count(id.toStdString()) > 0; };

    // Reset the rest so that extreme settings from a previous preset do not bleed through
    for (auto* p : getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
        {
            const auto& id = ranged->paramID;
            if (belongsToStage(id) || (isOptional(id) && !broughtByLast(id)) || values.count(id) > 0)
                continue;
            const float defNorm = ranged->getDefaultValue();
            if (std::abs(ranged->getValue() - defNorm) > 1e-4f)
            {
                history.touch(id);
                ranged->beginChangeGesture();
                ranged->setValueNotifyingHost(defNorm);
                ranged->endChangeGesture();
            }
        }
    }
    for (const auto& [id, value] : values)
        if (!belongsToStage(id))
            setParamPlainValue(id.toRawUTF8(), value);
}

void BellRoomAudioProcessor::randomizeBellForge()
{
    const EditHistory::Scope step(history);
    auto rf = [this](float lo, float hi) { return lo + uiRandom.nextFloat() * (hi - lo); };
    auto ri = [this](int lo, int hi) { return lo + uiRandom.nextInt(hi - lo + 1); };

    setParamPlainValue(ParamIDs::sampleBank, static_cast<float>(ri(0, 2)));
    setParamPlainValue(ParamIDs::sampleMix, rf(0.0f, 75.0f));
    setParamPlainValue(ParamIDs::strikeHardness, rf(20.0f, 90.0f));
    setParamPlainValue(ParamIDs::materialPreset, static_cast<float>(ri(0, 8)));
    setParamPlainValue(ParamIDs::inharmonicity, rf(0.75f, 1.38f));
    setParamPlainValue(ParamIDs::tierceTune, rf(-0.9f, 0.9f));
    setParamPlainValue(ParamIDs::humLevel, rf(10.0f, 110.0f));
    setParamPlainValue(ParamIDs::brightness, rf(30.0f, 95.0f));
    setParamPlainValue(ParamIDs::warbleDepth, rf(8.0f, 80.0f));
    setParamPlainValue(ParamIDs::warbleRate, rf(0.8f, 6.5f));
    setParamPlainValue(ParamIDs::modalDecay, rf(1.8f, 9.5f));
    setParamPlainValue(ParamIDs::hfDamp, rf(18.0f, 68.0f));
    setParamPlainValue(ParamIDs::pitchDrop, rf(-28.0f, 14.0f));

    setParamPlainValue(ParamIDs::partial1, rf(10.0f, 110.0f));
    setParamPlainValue(ParamIDs::partial2, rf(75.0f, 120.0f));
    for (size_t i = 2; i < 8; ++i)
        setParamPlainValue(ParamIDs::partialIDs[i], rf(5.0f, 75.0f / static_cast<float>(i)));

    setParamPlainValue(ParamIDs::clapperType, static_cast<float>(ri(0, 5)));
    setParamPlainValue(ParamIDs::clapperLevel, rf(12.0f, 60.0f));
    setParamPlainValue(ParamIDs::attackMs, (uiRandom.nextFloat() < 0.25f) ? rf(15.0f, 160.0f) : rf(0.4f, 6.0f));
    setParamPlainValue(ParamIDs::jingleAmount, rf(0.0f, 55.0f));
    setParamPlainValue(ParamIDs::sympathy, rf(10.0f, 60.0f));

    setParamPlainValue(ParamIDs::filterMode, static_cast<float>(ri(0, 3) == 3 ? 3 : 0));
    const bool tilts = apvts.getRawParameterValue(ParamIDs::filterMode)->load() > 2.5f;
    setParamPlainValue(ParamIDs::filterCutoff, tilts ? rf(400.0f, 3000.0f) : rf(5500.0f, 19500.0f));
    setParamPlainValue(ParamIDs::filterTilt, rf(-50.0f, 60.0f));
    setParamPlainValue(ParamIDs::saturation, rf(0.0f, 32.0f));
    setParamPlainValue(ParamIDs::stereoWidth, rf(80.0f, 135.0f));
    setParamPlainValue(ParamIDs::reverbMix, rf(24.0f, 60.0f));
    setParamPlainValue(ParamIDs::reverbSize, rf(40.0f, 92.0f));
    setParamPlainValue(ParamIDs::reverbDecay, rf(1.6f, 7.2f));
    setParamPlainValue(ParamIDs::reverbShimmer, (uiRandom.nextFloat() < 0.45f) ? rf(15.0f, 65.0f) : 0.0f);
}

void BellRoomAudioProcessor::triggerGuiNoteOn(int bellIndex, int midiNote, float velocity)
{
    synth.pushGuiEvent({ GuiMidiEvent::NoteOn, bellIndex, midiNote, velocity });
}

void BellRoomAudioProcessor::triggerGuiShake(int bellIndex, int midiNote, float velocity)
{
    synth.pushGuiEvent({ GuiMidiEvent::ShakeStrike, bellIndex, midiNote, velocity });
}

void BellRoomAudioProcessor::triggerGuiNoteOff(int bellIndex, int midiNote)
{
    synth.pushGuiEvent({ GuiMidiEvent::NoteOff, bellIndex, midiNote, 0.0f });
}

void BellRoomAudioProcessor::triggerKey(int midiNote, float velocity)
{
    synth.pushGuiEvent({ velocity > 0.0f ? GuiMidiEvent::KeyOn : GuiMidiEvent::KeyOff, 0, midiNote, velocity });
}

void BellRoomAudioProcessor::triggerPanic()
{
    // Bells that were set to ring at once would start again straight away
    const auto params = paramPointers.read();
    if (params.ringMethod > 0 && params.ringStart == 2)
        setParamPlainValue(ParamIDs::ringMethod, 0.0f);
    synth.pushGuiEvent({ GuiMidiEvent::Panic, 0, 0, 0.0f });
}

void BellRoomAudioProcessor::applyBellSet(int index)
{
    index = std::clamp(index, 0, kNumBellSets);
    const EditHistory::Scope step(history);
    setParamPlainValue(ParamIDs::bellSet, static_cast<float>(index));
    if (index == 0)
        return;
    for (const auto& [id, value] : getBellSetValues(index))
        if (id != ParamIDs::bellSet)
            setParamPlainValue(id.c_str(), value);
}

void BellRoomAudioProcessor::publishUserBells()
{
    userBellHandoff.publish(userBells.bells.empty() ? nullptr : std::make_unique<UserBellSet>(userBells));
    auto tree = userBells.toTree();
    {
        const juce::ScopedLock lock(savedLock);
        savedUserAudio.removeChild(savedUserAudio.getChildWithName("UserBells"), nullptr);
        if (tree.getNumChildren() > 0)
            savedUserAudio.appendChild(tree, nullptr);
    }
    ++changeCount;
}

juce::String BellRoomAudioProcessor::loadUserBells(const juce::Array<juce::File>& files)
{
    juce::String error;
    auto loaded = UserBellSet::fromFiles(files, error);
    if (loaded.bells.empty())
        return error.isNotEmpty() ? error : "No sounds found";
    userBells = std::move(loaded);
    publishUserBells();
    return error;
}

void BellRoomAudioProcessor::clearUserBells()
{
    userBells.bells.clear();
    publishUserBells();
}

void BellRoomAudioProcessor::setUserBellRoot(int index, double note)
{
    if (index < 0 || index >= static_cast<int>(userBells.bells.size()) || !std::isfinite(note))
        return;
    userBells.bells[static_cast<size_t>(index)].rootNote = std::clamp(note, 0.0, 127.0);
    publishUserBells();
}

juce::String BellRoomAudioProcessor::loadUserSpace(const juce::File& file)
{
    juce::String error;
    auto sound = UserSound::fromFile(file, 12.0, 2, error);
    if (!sound)
        return error;
    spaceReverb.setUserImpulse(sound->audio, sound->sampleRate);
    juce::ValueTree tree("UserSpace");
    tree.setProperty("name", sound->name, nullptr);
    tree.setProperty("audio", sound->packed.toBase64Encoding(), nullptr);
    userSpace = std::move(sound);
    {
        const juce::ScopedLock lock(savedLock);
        savedUserAudio.removeChild(savedUserAudio.getChildWithName("UserSpace"), nullptr);
        savedUserAudio.appendChild(tree, nullptr);
    }
    updateSpace();
    ++changeCount;
    return {};
}

void BellRoomAudioProcessor::clearUserSpace()
{
    userSpace.reset();
    spaceReverb.clearUserImpulse();
    const juce::ScopedLock lock(savedLock);
    savedUserAudio.removeChild(savedUserAudio.getChildWithName("UserSpace"), nullptr);
    ++changeCount;
}

void BellRoomAudioProcessor::updateSpace()
{
    spaceReverb.select(paramPointers.read().space);
}

juce::var BellRoomAudioProcessor::getSettings() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty("mpe", synth.mpeEnabled.load());
    o->setProperty("mpeRange", synth.mpeBendRange.load());
    o->setProperty("bendRange", synth.bendRange.load());
    o->setProperty("tuning", synth.tuning.toText());
    o->setProperty("lowPower3D", lowPower3D);
    o->setProperty("separateOutputs", separateOutputs.load());
    o->setProperty("midiOut", sendsMidi.load());
    o->setProperty("sensorPort", sensor.getPort());
    return juce::var(o);
}

void BellRoomAudioProcessor::setSettings(const juce::var& s)
{
    auto number = [&s](const char* id, double fallback, double low, double high)
    {
        const double value = s.hasProperty(id) ? static_cast<double>(s[id]) : fallback;
        return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
    };
    synth.mpeEnabled = static_cast<bool>(s.getProperty("mpe", false));
    synth.mpeBendRange = static_cast<float>(number("mpeRange", 48.0, 1.0, 96.0));
    synth.bendRange = static_cast<float>(number("bendRange", 2.0, 0.0, 24.0));
    lowPower3D = static_cast<bool>(s.getProperty("lowPower3D", false));
    separateOutputs = static_cast<bool>(s.getProperty("separateOutputs", false));
    sendsMidi = static_cast<bool>(s.getProperty("midiOut", false));
    synth.tuning.fromText(s["tuning"].toString());
    if (s.hasProperty("sensorPort"))
        sensor.listen(static_cast<int>(number("sensorPort", 0.0, 0.0, 65535.0)));
    ++changeCount;
}

void BellRoomAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    const auto preset = getCurrentPresetId();
    state.setProperty("currentProgram", PresetLibrary::isOwn(preset) ? 0 : preset.getIntValue(), nullptr);
    state.setProperty("ownPreset", PresetLibrary::isOwn(preset) ? preset : juce::String(), nullptr);
    // The phone's port isn't saved: a project shouldn't start listening to the network by itself
    auto settings = getSettings();
    settings.getDynamicObject()->removeProperty("sensorPort");
    state.setProperty("settings", juce::JSON::toString(settings, true), nullptr);
    state.setProperty("windowWidth", windowState.width.load(), nullptr);
    state.setProperty("windowHeight", windowState.height.load(), nullptr);
    state.setProperty("windowPage", windowState.page.load(), nullptr);
    {
        const juce::ScopedLock lock(savedLock);
        state.removeChild(state.getChildWithName("UserAudio"), nullptr);
        if (savedUserAudio.getNumChildren() > 0)
            state.appendChild(savedUserAudio.createCopy(), nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void BellRoomAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        if (tree.hasProperty("currentProgram"))
            nameCurrentPreset(tree["currentProgram"].toString());
        if (PresetLibrary::isOwn(tree["ownPreset"].toString()))
            nameCurrentPreset(tree["ownPreset"].toString());

        windowState.width = static_cast<int>(tree.getProperty("windowWidth", 1220));
        windowState.height = static_cast<int>(tree.getProperty("windowHeight", 780));
        windowState.page = static_cast<int>(tree.getProperty("windowPage", 0));

        const auto audio = tree.getChildWithName("UserAudio").createCopy();
        tree.removeChild(tree.getChildWithName("UserAudio"), nullptr);
        const auto settings = juce::JSON::parse(tree["settings"].toString());

        // Up to version 1.1 the cutoff set how far the tilt leaned. This keeps the sound of those projects
        auto saved = [&tree](const char* id) { return tree.getChildWithProperty("id", id); };
        if (!saved(ParamIDs::filterTilt).isValid() && static_cast<int>(saved(ParamIDs::filterMode).getProperty("value", 0)) == static_cast<int>(FilterMode::Tilt))
        {
            const double cutoff = saved(ParamIDs::filterCutoff).getProperty("value", 16000.0);
            const double bias = std::clamp((cutoff - 4000.0) / 14000.0, -0.6, 0.6);
            const double up = std::sqrt((1.0 + bias) / (1.0 - 0.35 * bias));
            tree.appendChild({ "PARAM", { { "id", ParamIDs::filterTilt }, { "value", 20.0 * std::log10(up) / 15.0 * 100.0 } } }, nullptr);
            saved(ParamIDs::filterCutoff).setProperty("value", std::min(8000.0, cutoff) / up, nullptr);
            if (auto velocity = saved(ParamIDs::filterVel); velocity.isValid())
                velocity.setProperty("value", 0.0, nullptr);
        }

        // A parameter that the project was saved without gets its default: it didn't exist yet
        for (auto* p : getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
                if (!tree.getChildWithProperty("id", ranged->paramID).isValid())
                    ranged->setValueNotifyingHost(ranged->getDefaultValue());
        apvts.replaceState(tree);

        setSettings(settings);
        userBells = UserBellSet::fromTree(audio.getChildWithName("UserBells"));
        publishUserBells();
        clearUserSpace();
        if (const auto saved = audio.getChildWithName("UserSpace"); saved.isValid())
        {
            juce::MemoryBlock data;
            if (data.fromBase64Encoding(saved["audio"].toString()))
                if (auto sound = UserSound::fromPacked(saved["name"].toString(), data))
                {
                    spaceReverb.setUserImpulse(sound->audio, sound->sampleRate);
                    userSpace = std::move(sound);
                    const juce::ScopedLock lock(savedLock);
                    savedUserAudio.appendChild(saved.createCopy(), nullptr);
                }
        }
        updateSpace();
        history.clear();
        abCompare.projectLoaded();
    }
}

juce::AudioProcessorEditor* BellRoomAudioProcessor::createEditor()
{
    return new BellRoomAudioProcessorEditor(*this);
}

} // namespace BellRoom

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BellRoom::BellRoomAudioProcessor();
}
