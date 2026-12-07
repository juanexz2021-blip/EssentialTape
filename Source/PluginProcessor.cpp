#include "PluginProcessor.h"
#include "PluginEditor.h"

TapeStopAudioProcessor::TapeStopAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    stopParam       = apvts.getRawParameterValue ("stop");
    timeParam       = apvts.getRawParameterValue ("time");
    finalSpeedParam = apvts.getRawParameterValue ("finalSpeed");
    curveParam      = apvts.getRawParameterValue ("curve");
}

juce::AudioProcessorValueTreeState::ParameterLayout TapeStopAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "stop", 1 }, "Frenar", false));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "time", 1 }, "Tiempo",
        NormalisableRange<float> (50.0f, 5000.0f, 1.0f, 0.5f), 1000.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "finalSpeed", 1 }, "Velocidad final",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "curve", 1 }, "Curva",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

void TapeStopAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    heldNotes.fill (false);
    heldCount = 0;
}

bool TapeStopAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void TapeStopAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();

        if (msg.isNoteOn())
        {
            const int n = msg.getNoteNumber();
            if (! heldNotes[(size_t) n]) { heldNotes[(size_t) n] = true; ++heldCount; }
        }
        else if (msg.isNoteOff())
        {
            const int n = msg.getNoteNumber();
            if (heldNotes[(size_t) n]) { heldNotes[(size_t) n] = false; --heldCount; }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            heldNotes.fill (false);
            heldCount = 0;
        }
    }

    tapestop::Params p;
    p.stop       = stopParam->load() > 0.5f || heldCount > 0;
    p.timeMs     = timeParam->load();
    p.finalSpeed = finalSpeedParam->load() * 0.01f;
    p.curve      = curveParam->load() * 0.01f;

    engine.process (buffer.getArrayOfWritePointers(),
                    juce::jmin (buffer.getNumChannels(), 2),
                    buffer.getNumSamples(),
                    p);

    currentSpeed.store ((float) engine.currentSpeed());
}

juce::AudioProcessorEditor* TapeStopAudioProcessor::createEditor()
{
    return new TapeStopAudioProcessorEditor (*this);
}

void TapeStopAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TapeStopAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapeStopAudioProcessor();
}
