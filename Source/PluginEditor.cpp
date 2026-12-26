#include "PluginEditor.h"
#include "BellRoomUIData.h"

namespace BellRoom
{

namespace
{
    juce::String getMimeTypeForFilename(const juce::String& filename)
    {
        if (filename.endsWithIgnoreCase(".html")) return "text/html; charset=utf-8";
        if (filename.endsWithIgnoreCase(".css"))  return "text/css; charset=utf-8";
        if (filename.endsWithIgnoreCase(".js"))   return "application/javascript; charset=utf-8";
        if (filename.endsWithIgnoreCase(".mjs"))  return "application/javascript; charset=utf-8";
        if (filename.endsWithIgnoreCase(".json")) return "application/json; charset=utf-8";
        if (filename.endsWithIgnoreCase(".svg"))  return "image/svg+xml";
        if (filename.endsWithIgnoreCase(".png"))  return "image/png";
        if (filename.endsWithIgnoreCase(".jpg") || filename.endsWithIgnoreCase(".jpeg")) return "image/jpeg";
        if (filename.endsWithIgnoreCase(".glb"))  return "model/gltf-binary";
        if (filename.endsWithIgnoreCase(".hdr"))  return "application/octet-stream";
        return "application/octet-stream";
    }

    const juce::StringArray pageNames { "stage", "forge", "tower", "about" };

#if JUCE_WINDOWS
    juce::File getWebViewUserDataDirectory()
    {
        auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("BellRoomPlugin")
                       .getChildFile("WebView2");
        dir.createDirectory();
        return dir;
    }
#endif
}

BellRoomAudioProcessorEditor::BellRoomAudioProcessorEditor(BellRoomAudioProcessor& owner)
    : AudioProcessorEditor(&owner),
      processorRef(owner)
{
    // Setting the limits already calls resized(), which would forget the saved size
    const int width = processorRef.windowState.width.load(), height = processorRef.windowState.height.load();
    setResizable(true, true);
    setResizeLimits(1040, 665, 2440, 1560);
    setSize(juce::jlimit(1040, 2440, width), juce::jlimit(665, 1560, height));

    auto options = juce::WebBrowserComponent::Options{}
#if JUCE_WINDOWS
        .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options(
            juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder(getWebViewUserDataDirectory())
                .withStatusBarDisabled()
                .withBackgroundColour(juce::Colour(0xff101513)))
#elif JUCE_MAC
        .withBackend(juce::WebBrowserComponent::Options::Backend::defaultBackend)
        .withAppleWkWebViewOptions(
            juce::WebBrowserComponent::Options::AppleWkWebView{})
#endif
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withNativeIntegrationEnabled(true)
        .withResourceProvider([](const juce::String& path)
        {
            return serveEmbeddedResource(path);
        })
        .withNativeFunction("getInitialState", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            completion(handleGetInitialState(args));
        })
        .withNativeFunction("setParam", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 2)
            {
                const juce::String id = args[0].toString();
                const float plainVal = static_cast<float>(double(args[1]));
                if (auto* param = processorRef.getAPVTS().getParameter(id))
                {
                    const float norm = param->convertTo0to1(plainVal);
                    const EditHistory::Scope step(processorRef.getHistory());
                    processorRef.getHistory().touch(id);
                    param->setValueNotifyingHost(norm);
                    // The page already shows this value: only what others change is sent to it
                    lastSentValues[static_cast<size_t>(param->getParameterIndex())] = param->getValue();
                }
            }
            completion({});
        })
        .withNativeFunction("beginGesture", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 1)
            {
                if (auto* param = processorRef.getAPVTS().getParameter(args[0].toString()))
                {
                    processorRef.getHistory().begin();
                    param->beginChangeGesture();
                }
            }
            completion({});
        })
        .withNativeFunction("endGesture", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 1)
            {
                if (auto* param = processorRef.getAPVTS().getParameter(args[0].toString()))
                {
                    param->endChangeGesture();
                    processorRef.getHistory().end();
                }
            }
            completion({});
        })
        .withNativeFunction("guiNoteOn", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 3)
                processorRef.triggerGuiNoteOn(int(args[0]), int(args[1]), static_cast<float>(double(args[2])));
            completion({});
        })
        .withNativeFunction("guiShake", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 3)
                processorRef.triggerGuiShake(int(args[0]), int(args[1]), static_cast<float>(double(args[2])));
            completion({});
        })
        .withNativeFunction("guiNoteOff", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 2)
                processorRef.triggerGuiNoteOff(int(args[0]), int(args[1]));
            completion({});
        })
        .withNativeFunction("guiKey", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 2)
                processorRef.triggerKey(int(args[0]), static_cast<float>(double(args[1])));
            completion({});
        })
        .withNativeFunction("loadPreset", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            // Nothing comes back if the file is gone
            if (args.isEmpty() || !processorRef.loadPreset(args[0].toString()))
                return completion({});
            auto& library = processorRef.getPresetLibrary();
            for (const auto& entry : library.getEntries())
                if (entry.id == args[0].toString())
                    library.addRecent(entry.key());
            completion(buildParamSnapshotVar());
        })
        .withNativeFunction("randomizeBell", [this](const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            processorRef.randomizeBellForge();
            completion(buildParamSnapshotVar());
        })
        .withNativeFunction("panic", [this](const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            processorRef.triggerPanic();
            completion({});
        })
        .withNativeFunction("command", [this](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            handleCommand(args, std::move(completion));
        })
        .withNativeFunction("openExternalUrl", [](const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion completion)
        {
            if (args.size() >= 1)
            {
                const juce::String urlStr = args[0].toString();
                if (urlStr.startsWith("https://"))
                    juce::URL(urlStr).launchInDefaultBrowser();
            }
            completion({});
        });

    webView = std::make_unique<juce::WebBrowserComponent>(options);
    addAndMakeVisible(*webView);
    webView->setBounds(getLocalBounds());
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    for (auto* p : processorRef.getParameters())
        lastSentValues.push_back(p->getValue());
    lastSentPreset = processorRef.getCurrentPresetId();

    startTimerHz(60);
}

BellRoomAudioProcessorEditor::~BellRoomAudioProcessorEditor()
{
    stopTimer();
    processorRef.getHistory().finish();
}

void BellRoomAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff101513));
}

void BellRoomAudioProcessorEditor::resized()
{
    if (webView == nullptr)
        return;
    webView->setBounds(getLocalBounds());
    processorRef.windowState.width = getWidth();
    processorRef.windowState.height = getHeight();
}

std::optional<juce::WebBrowserComponent::Resource> BellRoomAudioProcessorEditor::serveEmbeddedResource(const juce::String& urlPath)
{
    juce::String clean = urlPath;
    if (clean.contains("?"))
        clean = clean.upToFirstOccurrenceOf("?", false, false);
    if (clean.startsWith("/"))
        clean = clean.substring(1);
    if (clean.isEmpty())
        clean = "index.html";

    // juce_add_binary_data stores basename in originalFilenames!
    // Map clean path basename (and handle vendor/ vs textures/ collisions cleanly - none exist here)
    const juce::String targetBasename = clean.contains("/") ? clean.fromLastOccurrenceOf("/", false, false) : clean;

    for (int i = 0; i < BellRoomUIData::namedResourceListSize; ++i)
    {
        const juce::String origName = BellRoomUIData::originalFilenames[i];
        if (origName == targetBasename || origName == clean)
        {
            int dataSize = 0;
            if (const char* data = BellRoomUIData::getNamedResource(BellRoomUIData::namedResourceList[i], dataSize))
            {
                std::vector<std::byte> bytes(static_cast<size_t>(dataSize));
                std::memcpy(bytes.data(), data, static_cast<size_t>(dataSize));
                return juce::WebBrowserComponent::Resource { std::move(bytes), getMimeTypeForFilename(origName) };
            }
        }
    }

    return std::nullopt;
}

juce::var BellRoomAudioProcessorEditor::buildParamSnapshotVar() const
{
    auto* obj = new juce::DynamicObject();
    for (auto* p : processorRef.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
            obj->setProperty(ranged->paramID, static_cast<double>(ranged->convertFrom0to1(ranged->getValue())));
    }
    return juce::var(obj);
}

juce::var BellRoomAudioProcessorEditor::buildPresetsVar() const
{
    const auto& library = processorRef.getPresetLibrary();
    const auto entries = library.getEntries();
    juce::Array<juce::var> list, favourites, recent;
    for (const auto& entry : entries)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("id", entry.id);
        o->setProperty("name", entry.name);
        o->setProperty("category", entry.category);
        o->setProperty("note", entry.note);
        o->setProperty("own", entry.own);
        list.add(juce::var(o));
    }
    for (const auto& id : library.getFavourites(entries))
        favourites.add(id);
    for (const auto& id : library.getRecent(entries))
        recent.add(id);
    auto* root = new juce::DynamicObject();
    root->setProperty("presets", list);
    root->setProperty("favourites", favourites);
    root->setProperty("recent", recent);
    return juce::var(root);
}

juce::File BellRoomAudioProcessorEditor::writeTake() const
{
    auto& recorder = processorRef.getRecorder();
    recorder.collect();
    if (recorder.getNumStrokes() == 0)
        return {};
    // In a folder that stays: some hosts keep a link to the file instead of copying it
    const auto file = PresetLibrary::getUserFolder().getChildFile("Takes").getChildFile(
        "Bells " + recorder.getTakeTime().formatted("%Y-%m-%d %H.%M.%S") + ".mid");
    file.getParentDirectory().createDirectory();
    juce::MemoryOutputStream bytes;
    if (!recorder.createMidiFile().writeTo(bytes) || !file.replaceWithData(bytes.getData(), bytes.getDataSize()))
        return {};
    return file;
}

juce::var BellRoomAudioProcessorEditor::buildExtrasVar() const
{
    auto* root = new juce::DynamicObject();
    root->setProperty("settings", processorRef.getSettings());

    const auto& tuning = processorRef.getSynth().tuning;
    root->setProperty("tuningName", tuning.isActive() || tuning.getName() != "Standard" ? tuning.getName() : juce::String("Standard"));
    root->setProperty("followsMts", tuning.followsMts());
    root->setProperty("mtsConnected", tuning.isMtsConnected());
    juce::Array<juce::var> scales;
    for (const auto& scale : NoteTuning::getBuiltIns())
        scales.add(scale.name);
    root->setProperty("scales", scales);

    juce::Array<juce::var> bells;
    for (const auto& bell : processorRef.getUserBells().bells)
    {
        auto* b = new juce::DynamicObject();
        b->setProperty("name", bell.name);
        b->setProperty("root", bell.rootNote);
        b->setProperty("layers", bell.hard.audio.getNumSamples() > 0 ? 2 : 1);
        bells.add(juce::var(b));
    }
    root->setProperty("userBells", bells);
    root->setProperty("userSpace", processorRef.getUserSpaceName());

    juce::Array<juce::var> addresses;
    for (const auto& address : juce::IPAddress::getAllAddresses(false))
        if (!address.toString().startsWith("127.") && !address.toString().startsWith("169.254."))
            addresses.add(address.toString());
    root->setProperty("addresses", addresses);
    return juce::var(root);
}

void BellRoomAudioProcessorEditor::handleCommand(const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion done)
{
    const auto name = args.isEmpty() ? juce::String() : args[0].toString();
    const auto value = args.size() > 1 ? args[1] : juce::var();
    // Every command answers with a message for the user, empty if there is nothing to say
    auto choose = [this, &done](const juce::String& title, const juce::String& types, bool several, std::function<juce::String(const juce::Array<juce::File>&)> use)
    {
        fileChooser = std::make_unique<juce::FileChooser>(title, juce::File(), types);
        const int flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
                          | (several ? juce::FileBrowserComponent::canSelectMultipleItems : 0);
        fileChooser->launchAsync(flags, [done, use = std::move(use)](const juce::FileChooser& chooser)
        {
            const auto files = chooser.getResults();
            done(files.isEmpty() ? juce::String() : use(files));
        });
    };
    const juce::String soundTypes("*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");

    if (name == "page")
        processorRef.windowState.page = std::max(0, pageNames.indexOf(value.toString()));
    else if (name == "undo")
        processorRef.getHistory().undo();
    else if (name == "redo")
        processorRef.getHistory().redo();
    else if (name == "compare")
        processorRef.getABCompare().toggle();
    else if (name == "copyToOther")
        processorRef.getABCompare().copyToOther();
    else if (name == "presets")
        return done(buildPresetsVar());
    else if (name == "favourite" && args.size() > 2)
        processorRef.getPresetLibrary().setFavourite(value.toString(), static_cast<bool>(args[2]));
    else if (name == "presetExists" && args.size() > 2)
        return done(processorRef.getPresetLibrary().exists(processorRef.getPresetLibrary().getIdFor(value.toString(), args[2].toString())));
    else if (name == "savePreset" && args.size() > 3)
    {
        auto& library = processorRef.getPresetLibrary();
        const auto id = library.getIdFor(value.toString(), args[2].toString());
        auto sound = processorRef.captureSound();
        sound.note = args[3].toString().trim();
        if (id.isEmpty())
            return done("Please give the preset a name");
        if (!library.save(id, sound))
            return done("The preset could not be written to " + library.folder.getFullPathName());
        processorRef.nameCurrentPreset(id);
    }
    else if (name == "renamePreset" && args.size() > 2)
    {
        const auto id = processorRef.getPresetLibrary().rename(value.toString(), args[2].toString());
        if (id.isEmpty())
            return done("That name is taken or can't be used");
        if (processorRef.getCurrentPresetId() == value.toString())
            processorRef.nameCurrentPreset(id);
    }
    else if (name == "removePreset")
    {
        if (!processorRef.getPresetLibrary().remove(value.toString()))
            return done("The preset could not be moved to the bin");
    }
    else if (name == "presetFolder")
    {
        processorRef.getPresetLibrary().folder.createDirectory();
        processorRef.getPresetLibrary().folder.revealToUser();
    }
    else if (name == "record")
    {
        if (static_cast<bool>(value))
            processorRef.getRecorder().start();
        else
            processorRef.getRecorder().stop();
    }
    else if (name == "clearTake")
        processorRef.getRecorder().clear();
    else if (name == "dragTake")
    {
        const auto file = writeTake();
        if (file == juce::File())
            return done("There is nothing in the take yet");
        done(juce::String());
        const auto drag = [file, safe = juce::Component::SafePointer<juce::WebBrowserComponent>(webView.get())]
        {
            if (safe != nullptr)
                juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, safe);
        };
       #if JUCE_MAC
        drag(); // starts from the mouse event that is being handled
       #else
        juce::MessageManager::callAsync(drag); // the page may not wait for the end of it
       #endif
        return;
    }
    else if (name == "saveTake")
    {
        const auto take = writeTake();
        if (take == juce::File())
            return done("There is nothing in the take yet");
        fileChooser = std::make_unique<juce::FileChooser>("Save the take", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(take.getFileName()), "*.mid");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                                 [done, take](const juce::FileChooser& chooser)
        {
            const auto target = chooser.getResult();
            done(target == juce::File() || take.copyFileTo(target.withFileExtension("mid")) ? juce::String() : juce::String("The file could not be written"));
        });
        return;
    }
    else if (name == "bellSet")
        processorRef.applyBellSet(static_cast<int>(value));
    else if (name == "course")
    {
        juce::StringArray rows;
        const int method = static_cast<int>(value);
        if (method > 0 && method <= static_cast<int>(kRingingMethods.size()))
        {
            const auto& course = processorRef.getSynth().getRinger().getCourse(method);
            for (const auto& row : course.rows)
            {
                juce::String text;
                for (int i = 0; i < course.bells; ++i)
                    text << juce::String("1234567890ET").substring(row[static_cast<size_t>(i)], row[static_cast<size_t>(i)] + 1);
                rows.add(text);
            }
        }
        return done(rows);
    }
    else if (name == "loadBells")
        return choose("Choose recordings of bells", soundTypes, true, [this](const auto& files) { return processorRef.loadUserBells(files); });
    else if (name == "clearBells")
        processorRef.clearUserBells();
    else if (name == "bellRoot" && args.size() > 2)
        processorRef.setUserBellRoot(static_cast<int>(value), static_cast<double>(args[2]));
    else if (name == "loadSpace")
        return choose("Choose an impulse response", soundTypes, false, [this](const auto& files) { return processorRef.loadUserSpace(files.getFirst()); });
    else if (name == "clearSpace")
        processorRef.clearUserSpace();
    else if (name == "loadTuning")
        return choose("Choose a Scala scale or keyboard map", "*.scl;*.kbm", false, [this](const auto& files)
        {
            auto& tuning = processorRef.getSynth().tuning;
            const auto file = files.getFirst();
            const auto error = file.hasFileExtension("kbm") ? tuning.setKeyboardMap(file.loadFileAsString())
                                                            : tuning.setScale(file.loadFileAsString(), file.getFileNameWithoutExtension());
            processorRef.setSettings(processorRef.getSettings());
            return error;
        });
    else if (name == "tuning")
    {
        auto& tuning = processorRef.getSynth().tuning;
        if (value.toString() == "Standard")
            tuning.setStandard();
        for (const auto& scale : NoteTuning::getBuiltIns())
            if (value.toString() == scale.name)
                tuning.setScale(NoteTuning::toScale(scale), scale.name);
        processorRef.setSettings(processorRef.getSettings());
    }
    else if (name == "followMts")
    {
        processorRef.getSynth().tuning.setFollowsMts(static_cast<bool>(value));
        processorRef.setSettings(processorRef.getSettings());
    }
    else if (name == "settings" && value.isObject())
    {
        // Only what the page sends changes
        const auto settings = processorRef.getSettings();
        for (const auto& property : value.getDynamicObject()->getProperties())
            settings.getDynamicObject()->setProperty(property.name, property.value);
        processorRef.setSettings(settings);
        const int port = static_cast<int>(settings["sensorPort"]);
        if (port != 0 && processorRef.getSensorPort() != port)
            return done("Port " + juce::String(port) + " is already in use");
    }
    done(juce::String());
}

juce::var BellRoomAudioProcessorEditor::handleGetInitialState(const juce::Array<juce::var>&)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("extras", buildExtrasVar());

    root->setProperty("params", buildParamSnapshotVar());
    root->setProperty("currentPreset", processorRef.getCurrentPresetId());

    root->setProperty("library", buildPresetsVar());
    root->setProperty("version", BELL_ROOM_VERSION);
    root->setProperty("page", pageNames[processorRef.windowState.page.load()]);

    // What the page needs to draw the sound as the engine makes it
    auto* ranges = new juce::DynamicObject();
    for (auto* p : processorRef.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(p))
        {
            const auto& range = ranged->getNormalisableRange();
            ranges->setProperty(ranged->paramID, juce::Array<juce::var> { range.start, range.end, range.interval, ranged->convertFrom0to1(ranged->getDefaultValue()), range.skew });
        }
    }
    root->setProperty("ranges", juce::var(ranges));

    auto bell = [](const auto& ratios, const auto& amps, bool hasTierce)
    {
        juce::Array<juce::var> r, a;
        for (size_t k = 0; k < 8; ++k)
        {
            r.add(ratios[k]);
            a.add(amps[k]);
        }
        auto* o = new juce::DynamicObject();
        o->setProperty("ratios", r);
        o->setProperty("amps", a);
        o->setProperty("tierce", hasTierce);
        return juce::var(o);
    };
    juce::Array<juce::var> materials, bellSets;
    for (int i = 0; i < ModalBellVoice::kNumMaterials; ++i)
        materials.add(bell(ModalBellVoice::getMaterialSpec(i).ratios, ModalBellVoice::getMaterialSpec(i).baseAmps, true));
    for (int i = 1; i <= kNumBellSets; ++i)
        bellSets.add(bell(getBellSet(i).ratios, getBellSet(i).amps, getBellSet(i).hasTierce));
    root->setProperty("materials", materials);
    root->setProperty("bellSets", bellSets);

    return juce::var(root);
}

void BellRoomAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr || !isShowing())
        return;

    // 1) What sounds at the moment. Nothing is sent while nothing changes
    auto& tel = processorRef.getSynth().telemetry;
    auto rounded = [](float value) { return std::round(static_cast<double>(value) * 1000.0) / 1000.0; };
    auto* live = new juce::DynamicObject();
    const juce::var liveVar(live);
    juce::Array<juce::var> bells;
    for (const auto& bell : tel.bells)
        bells.add(juce::Array<juce::var> { static_cast<int>(bell.strikeCounter.load(std::memory_order_relaxed)), static_cast<int>(bell.held.load(std::memory_order_relaxed)),
                                           rounded(bell.lastVelocity.load(std::memory_order_relaxed)), rounded(bell.shakeEnergy.load(std::memory_order_relaxed)),
                                           bell.lastMidiNote.load(std::memory_order_relaxed) });
    live->setProperty("bells", bells);
    live->setProperty("modWheel", rounded(tel.modWheel.load(std::memory_order_relaxed)));
    live->setProperty("polyAT", rounded(tel.maxPolyAT.load(std::memory_order_relaxed)));
    live->setProperty("voices", tel.activeVoices.load(std::memory_order_relaxed));
    live->setProperty("peakL", rounded(tel.peakL.exchange(0.0f, std::memory_order_relaxed)));
    live->setProperty("peakR", rounded(tel.peakR.exchange(0.0f, std::memory_order_relaxed)));
    live->setProperty("bpm", rounded(tel.bpm.load(std::memory_order_relaxed)));
    live->setProperty("canUndo", processorRef.getHistory().canUndo());
    live->setProperty("canRedo", processorRef.getHistory().canRedo());
    live->setProperty("showsB", processorRef.getABCompare().isB());
    live->setProperty("technique", tel.technique.load(std::memory_order_relaxed));
    live->setProperty("ringRow", tel.ringingRowNumber.load(std::memory_order_relaxed));
    juce::String row;
    for (auto packed = tel.ringingRow.load(std::memory_order_relaxed); packed != 0; packed >>= 4)
        row << juce::String("?1234567890ET").substring(static_cast<int>(packed & 15), static_cast<int>(packed & 15) + 1);
    live->setProperty("ringBells", row);
    auto& recorder = processorRef.getRecorder();
    live->setProperty("take", juce::Array<juce::var> { recorder.isRecording(), recorder.getNumStrokes(), std::round(recorder.getLength()) });
    live->setProperty("asWritten", tel.asWritten.load(std::memory_order_relaxed));

    // A few more after the last change, so that the meters can fall and what was lit can go out
    if (const auto text = juce::JSON::toString(liveVar, true); text != lastLive)
    {
        lastLive = text;
        repeats = 60;
    }
    if (repeats > 0)
    {
        --repeats;
        webView->emitEventIfBrowserIsVisible("dspState", liveVar);
    }

    if (const int count = processorRef.getChangeCount(); count != lastChangeCount)
    {
        lastChangeCount = count;
        webView->emitEventIfBrowserIsVisible("extras", buildExtrasVar());
    }

    // 2) What the host, a preset or an undo has changed
    auto* changed = new juce::DynamicObject();
    const juce::var changedVar(changed);
    const auto& parameters = processorRef.getParameters();
    for (int i = 0; i < parameters.size(); ++i)
    {
        const float value = parameters[i]->getValue();
        auto& sent = lastSentValues[static_cast<size_t>(i)];
        if (juce::exactlyEqual(value, sent))
            continue;
        sent = value;
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameters[i]))
            changed->setProperty(ranged->paramID, static_cast<double>(ranged->convertFrom0to1(value)));
    }
    if (const auto preset = processorRef.getCurrentPresetId(); preset != lastSentPreset)
    {
        lastSentPreset = preset;
        changed->setProperty("_currentPreset", preset);
    }
    if (!changed->getProperties().isEmpty())
        webView->emitEventIfBrowserIsVisible("paramsSync", changedVar);
}

} // namespace BellRoom
