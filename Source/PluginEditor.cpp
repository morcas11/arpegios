#include "PluginEditor.h"

MorcasARPEditor::MorcasARPEditor(MorcasARPProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(560, 350);
    title.setText("MORCAS ARP", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff2f2f2));
    addAndMakeVisible(title);

    addAndMakeVisible(enabled);
    enabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters, "enabled", enabled);

    direction.addItemList({ "UP", "DOWN", "UP / DOWN", "RANDOM" }, 1);
    rate.addItemList({ "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" }, 1);
    addAndMakeVisible(direction); addAndMakeVisible(rate);
    directionAttachment = std::make_unique<ComboAttachment>(processor.parameters, "mode", direction);
    rateAttachment = std::make_unique<ComboAttachment>(processor.parameters, "rate", rate);

    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 55, 22);
        addAndMakeVisible(s);
        l.setText(text, juce::dontSendNotification);
        l.setColour(juce::Label::textColourId, juce::Colour(0xffc8c8c8));
        addAndMakeVisible(l);
    };
    setupSlider(gate, gateLabel, "GATE");
    setupSlider(octaves, octaveLabel, "OCTAVES");
    setupSlider(swing, swingLabel, "SWING");
    setupSlider(bars, barsLabel, "EXPORT BARS");

    gateAttachment = std::make_unique<SliderAttachment>(processor.parameters, "gate", gate);
    octaveAttachment = std::make_unique<SliderAttachment>(processor.parameters, "octaves", octaves);
    swingAttachment = std::make_unique<SliderAttachment>(processor.parameters, "swing", swing);
    barsAttachment = std::make_unique<SliderAttachment>(processor.parameters, "bars", bars);
    octaves.setNumDecimalPlacesToDisplay(0);
    bars.setNumDecimalPlacesToDisplay(0);

    chordLabel.setText("Play a chord into this MIDI effect to capture it for export.", juce::dontSendNotification);
    chordLabel.setColour(juce::Label::textColourId, juce::Colour(0xffa8d8c8));
    addAndMakeVisible(chordLabel);
    addAndMakeVisible(exportButton);
    exportButton.onClick = [this]
    {
        fileChooser.launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& chooser)
            {
                const auto file = chooser.getResult().withFileExtension(".mid");
                if (file == juce::File{}) return;
                const bool ok = processor.exportCapturedChordToMidi(file);
                juce::AlertWindow::showMessageBoxAsync(ok ? juce::AlertWindow::InfoIcon : juce::AlertWindow::WarningIcon,
                    ok ? "MIDI exported" : "Export failed",
                    ok ? "Your arpeggio MIDI file was created." : "Play a chord first, then try exporting again.");
            });
    };
}

void MorcasARPEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff151719));
    g.setColour(juce::Colour(0xff262b2e));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(10.0f), 12.0f);
    g.setColour(juce::Colour(0xff72d6b3));
    g.fillRoundedRectangle(juce::Rectangle<float>(24.0f, 65.0f, 512.0f, 2.0f), 1.0f);
}

void MorcasARPEditor::resized()
{
    title.setBounds(24, 18, 260, 38);
    enabled.setBounds(400, 22, 130, 28);
    direction.setBounds(24, 86, 245, 30);
    rate.setBounds(290, 86, 245, 30);

    gateLabel.setBounds(24, 135, 90, 22); gate.setBounds(115, 132, 420, 26);
    octaveLabel.setBounds(24, 177, 90, 22); octaves.setBounds(115, 174, 420, 26);
    swingLabel.setBounds(24, 219, 90, 22); swing.setBounds(115, 216, 420, 26);
    barsLabel.setBounds(24, 261, 90, 22); bars.setBounds(115, 258, 160, 26);
    exportButton.setBounds(350, 255, 185, 34);
    chordLabel.setBounds(24, 306, 510, 24);
}
