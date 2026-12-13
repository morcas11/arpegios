#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int midiTicksPerQuarter = 960;
    double getParam(const juce::AudioProcessorValueTreeState& state, const char* id)
    {
        if (auto* p = state.getRawParameterValue(id)) return (double) *p;
        return 0.0;
    }
}

MorcasARPProcessor::MorcasARPProcessor()
    : AudioProcessor(BusesProperties()),
      parameters(*this, nullptr, "MORCAS_ARP_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MorcasARPProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "enabled", 1 }, "ARP Enabled", true));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "mode", 1 }, "Direction",
        StringArray { "Up", "Down", "Up/Down", "Random" }, 0));
    p.push_back(std::make_unique<AudioParameterChoice>(ParameterID { "rate", 1 }, "Rate",
        StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" }, 3));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "gate", 1 }, "Gate", NormalisableRange<float>(0.05f, 1.0f, 0.01f), 0.70f));
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "octaves", 1 }, "Octaves", 1, 4, 1));
    p.push_back(std::make_unique<AudioParameterFloat>(ParameterID { "swing", 1 }, "Swing", NormalisableRange<float>(0.0f, 0.75f, 0.01f), 0.0f));
    p.push_back(std::make_unique<AudioParameterBool>(ParameterID { "hold", 1 }, "Hold", false));
    p.push_back(std::make_unique<AudioParameterInt>(ParameterID { "bars", 1 }, "Export Bars", 1, 16, 4));
    return { p.begin(), p.end() };
}

void MorcasARPProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    lastOutputNote = -1;
    lastOutputOffPpq = -1.0;
    lastStepPpq = -1.0;
}

bool MorcasARPProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet().isDisabled() && layouts.getMainOutputChannelSet().isDisabled();
}

void MorcasARPProcessor::rememberNoteOn(int note, int)
{
    // A fresh chord begins when the previous held chord has been released.
    if (heldNotes.isEmpty()) capturedChord.clear();
    if (!heldNotes.contains(note)) heldNotes.add(note);
    if (!capturedChord.contains(note)) capturedChord.add(note);
    heldNotes.sort();
    capturedChord.sort();
}

void MorcasARPProcessor::rememberNoteOff(int note)
{
    heldNotes.removeAllInstancesOf(note);
}

int MorcasARPProcessor::chooseNoteForStep(int stepIndex) const
{
    if (heldNotes.isEmpty()) return -1;
    const int octaveCount = juce::jlimit(1, 4, (int) getParam(parameters, "octaves"));
    juce::Array<int> expanded;
    for (int octave = 0; octave < octaveCount; ++octave)
        for (auto n : heldNotes)
            if (n + octave * 12 <= 127) expanded.add(n + octave * 12);
    if (expanded.isEmpty()) return -1;

    const int mode = (int) getParam(parameters, "mode");
    const int count = expanded.size();
    switch (mode)
    {
        case 1: return expanded.getUnchecked(count - 1 - (stepIndex % count));
        case 2:
        {
            if (count == 1) return expanded[0];
            const int period = count * 2 - 2;
            const int pos = stepIndex % period;
            return expanded[pos < count ? pos : period - pos];
        }
        case 3:
            return expanded.getUnchecked(juce::Random::getSystemRandom().nextInt(count));
        default: return expanded.getUnchecked(stepIndex % count);
    }
}

void MorcasARPProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();
    juce::MidiBuffer incoming;
    incoming.swapWith(midi);
    midi.clear();

    for (const auto metadata : incoming)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) rememberNoteOn(msg.getNoteNumber(), msg.getVelocity());
        else if (msg.isNoteOff() && getParam(parameters, "hold") < 0.5) rememberNoteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) heldNotes.clear();
    }

    if (getParam(parameters, "enabled") < 0.5 || heldNotes.isEmpty())
    {
        if (lastOutputNote >= 0) midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), 0);
        lastOutputNote = -1;
        return;
    }

    auto* playHead = getPlayHead();
    if (playHead == nullptr)
    {
        if (lastOutputNote >= 0) midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), 0);
        lastOutputNote = -1;
        return;
    }
    auto position = playHead->getPosition();
    if (!position.hasValue() || !position->getPpqPosition().hasValue())
    {
        if (lastOutputNote >= 0) midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), 0);
        lastOutputNote = -1;
        return;
    }

    const auto bpmValue = position->getBpm();
    const double bpm = bpmValue.hasValue() ? *bpmValue : 120.0;
    const double startPpq = *position->getPpqPosition();
    const double secondsPerBeat = 60.0 / juce::jmax(1.0, bpm);
    const double blockBeats = (double) audio.getNumSamples() / currentSampleRate / secondsPerBeat;

    static constexpr double rates[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 16.0 };
    const int rateIndex = juce::jlimit(0, 6, (int) getParam(parameters, "rate"));
    const double stepBeats = rates[rateIndex];
    if (lastStepPpq >= 0.0 && startPpq < lastStepPpq - stepBeats)
    {
        lastStepPpq = -1.0;
        lastOutputNote = -1;
    }
    const double gate = getParam(parameters, "gate");
    const double swing = getParam(parameters, "swing");
    const double endPpq = startPpq + blockBeats;
    const int numSamples = audio.getNumSamples();

    auto sampleForPpq = [&](double ppq)
    {
        return juce::jlimit(0, juce::jmax(0, numSamples - 1),
            (int) std::llround((ppq - startPpq) * secondsPerBeat * currentSampleRate));
    };

    if (lastOutputNote >= 0 && lastOutputOffPpq >= startPpq && lastOutputOffPpq < endPpq)
    {
        midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), sampleForPpq(lastOutputOffPpq));
        lastOutputNote = -1;
    }

    const auto firstStep = (long long) std::floor(startPpq / stepBeats);
    const auto lastStep = (long long) std::floor(endPpq / stepBeats) + 1;
    for (long long absoluteStep = firstStep; absoluteStep <= lastStep; ++absoluteStep)
    {
        double stepPpq = (double) absoluteStep * stepBeats;
        if ((absoluteStep & 1LL) != 0) stepPpq += swing * stepBeats * 0.5;
        if (stepPpq < startPpq || stepPpq >= endPpq || stepPpq <= lastStepPpq) continue;

        const int note = chooseNoteForStep((int) absoluteStep);
        if (note < 0) continue;
        const int onSample = sampleForPpq(stepPpq);
        if (lastOutputNote >= 0)
            midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), onSample);
        midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 100), onSample);
        lastOutputNote = note;
        lastOutputOffPpq = stepPpq + stepBeats * gate;
        lastStepPpq = stepPpq;
    }

    if (lastOutputNote >= 0 && lastOutputOffPpq >= startPpq && lastOutputOffPpq < endPpq)
    {
        midi.addEvent(juce::MidiMessage::noteOff(1, lastOutputNote), sampleForPpq(lastOutputOffPpq));
        lastOutputNote = -1;
    }
    // If the host stops or jumps, reset the step cursor to avoid stale scheduling.
    if (blockBeats <= 0.0) { lastStepPpq = -1.0; lastOutputNote = -1; }
}

bool MorcasARPProcessor::exportCapturedChordToMidi(const juce::File& destination)
{
    if (capturedChord.isEmpty() || !destination.hasFileExtension(".mid")) return false;
    juce::MidiMessageSequence sequence;
    const double bpm = 120.0;
    const double stepBeats = 0.25;
    const double gate = getParam(parameters, "gate");
    const int bars = (int) getParam(parameters, "bars");
    const int mode = (int) getParam(parameters, "mode");
    const int octaves = (int) getParam(parameters, "octaves");
    juce::Array<int> notes;
    for (int o = 0; o < octaves; ++o)
        for (auto n : capturedChord)
            if (n + o * 12 <= 127) notes.add(n + o * 12);
    if (notes.isEmpty()) return false;

    int step = 0;
    const int totalSteps = bars * 16;
    for (int i = 0; i < totalSteps; ++i)
    {
        int idx = i % notes.size();
        if (mode == 1) idx = notes.size() - 1 - idx;
        else if (mode == 2 && notes.size() > 1)
        {
            const int period = notes.size() * 2 - 2;
            const int pos = i % period;
            idx = pos < notes.size() ? pos : period - pos;
        }
        else if (mode == 3) idx = juce::Random::getSystemRandom().nextInt(notes.size());
        const double onBeat = i * stepBeats;
        const double offBeat = onBeat + stepBeats * gate;
        // JUCE MidiMessageSequence timestamps are seconds. At 120 BPM, one beat = 0.5 seconds.
        sequence.addEvent(juce::MidiMessage::noteOn(1, notes[idx], (juce::uint8) 100), onBeat * 0.5);
        sequence.addEvent(juce::MidiMessage::noteOff(1, notes[idx]), offBeat * 0.5);
        ++step;
    }
    sequence.addEvent(juce::MidiMessage::tempoMetaEvent(500000), 0.0);
    sequence.updateMatchedPairs();
    juce::MidiFile file;
    file.setTicksPerQuarterNote(midiTicksPerQuarter);
    file.addTrack(sequence);
    juce::FileOutputStream stream(destination);
    if (!stream.openedOk()) return false;
    return file.writeTo(stream);
}

juce::String MorcasARPProcessor::getCapturedChordDescription() const
{
    if (capturedChord.isEmpty()) return "No chord captured";
    juce::String result;
    for (auto n : capturedChord)
    {
        if (result.isNotEmpty()) result << "  ";
        result << juce::MidiMessage::getMidiNoteName(n, true, true, 3);
    }
    return result;
}

juce::AudioProcessorEditor* MorcasARPProcessor::createEditor() { return new MorcasARPEditor(*this); }

void MorcasARPProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MorcasARPProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MorcasARPProcessor(); }
