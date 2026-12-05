#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <map>
#include <string>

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
    static std::optional<juce::WebBrowserComponent::Resource> serveEmbeddedResource(const juce::String& urlPath);

    BellRoomAudioProcessor& processorRef;
    std::unique_ptr<juce::WebBrowserComponent> webView;
    std::map<std::string, float> lastSentParamValues;
    int lastSentProgram = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BellRoomAudioProcessorEditor)
};

} // namespace BellRoom
