#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <vector>

namespace BellRoom
{

class BellRoomAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit BellRoomAudioProcessorEditor(BellRoomAudioProcessor& owner);
    ~BellRoomAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    juce::var handleGetInitialState(const juce::Array<juce::var>& args);
    juce::var buildParamSnapshotVar() const;
    /** What the page needs besides parameters: settings, tuning, the user's own sounds */
    juce::var buildExtrasVar() const;
    juce::var buildPresetsVar() const;
    /** Writes the recorded take to a file. Null if there is nothing in it */
    juce::File writeTake() const;
    void handleCommand(const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion done);
    static std::optional<juce::WebBrowserComponent::Resource> serveEmbeddedResource(const juce::String& urlPath);

    BellRoomAudioProcessor& processorRef;
    std::unique_ptr<juce::WebBrowserComponent> webView;
    std::vector<float> lastSentValues; // 0 to 1, in the order of the parameters
    juce::String lastLive;
    int repeats = 0;
    juce::String lastSentPreset;
    int lastChangeCount = -1;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BellRoomAudioProcessorEditor)
};

} // namespace BellRoom
