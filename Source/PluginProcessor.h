#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include "TapeStopEngine.h"

class TapeStopAudioProcessor : public juce::AudioProcessor
{
public:
    TapeStopAudioProcessor();
    ~TapeStopAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Essential Tape"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // velocidad actual de la cinta (1 = normal), para mostrarla en la interfaz
    float getCurrentSpeed() const { return currentSpeed.load(); }

private:
    std::atomic<float> currentSpeed { 1.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    tapestop::Engine engine;

    std::atomic<float>* stopParam       = nullptr;
    std::atomic<float>* timeParam       = nullptr;
    std::atomic<float>* finalSpeedParam = nullptr;
    std::atomic<float>* curveParam      = nullptr;

    // notas MIDI sostenidas: mientras haya alguna, el efecto frena
    std::array<bool, 128> heldNotes {};
    int heldCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeStopAudioProcessor)
};
