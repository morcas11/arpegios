#pragma once
#include <JuceHeader.h>

class MorcasARPProcessor : public juce::AudioProcessor
{
public:
    MorcasARPProcessor();
    ~MorcasARPProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MORCAS ARP"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double get tailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    bool exportCapturedChordToMidi(const juce::File& destination);
    juce::String getCapturedChordDescription() const;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void rememberNoteOn(int note, int velocity);
    void rememberNoteOff(int note);
    int chooseNoteForStep(int stepIndex) const;

    double currentSampleRate = 44100.0;
    juce::Array<int> heldNotes;
    juce::Array<int> capturedChord;
    int lastOutputNote = -1;
    double lastOutputOffPpq = -1.0;
    double lastStepPpq = -1.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MorcasARPProcessor)
};
