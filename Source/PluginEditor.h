#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MorcasARPEditor : public juce::AudioProcessorEditor
{
public:
    explicit MorcasARPEditor(MorcasARPProcessor&);
    ~MorcasARPEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    MorcasARPProcessor& processor;
    juce::ToggleButton enabled { "ARP ON" };
    juce::ComboBox direction, rate;
    juce::Slider gate, octaves, swing, bars;
    juce::Label directionLabel, rateLabel, gateLabel, octaveLabel, swingLabel, barsLabel, chordLabel, title;
    juce::TextButton exportButton { "EXPORT MIDI" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enabledAttachment;
    std::unique_ptr<ComboAttachment> directionAttachment, rateAttachment;
    std::unique_ptr<SliderAttachment> gateAttachment, octaveAttachment, swingAttachment, barsAttachment;
    juce::FileChooser fileChooser { "Export MORCAS ARP MIDI", juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("MORCAS-ARP.mid"), "*.mid" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MorcasARPEditor)
};
