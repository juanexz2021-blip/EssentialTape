#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// ---------- piezas de la interfaz ----------

// Dos carretes de cinta que giran al ritmo de la velocidad actual.
class ReelComponent : public juce::Component
{
public:
    void setSpeed (float s) { speed = s; }
    void advance()          { angle += speed * 0.20f; repaint(); }
    void paint (juce::Graphics&) override;

private:
    void drawReel (juce::Graphics&, juce::Point<float> centre, float radius, float rotation);

    float speed = 1.0f, angle = 0.0f;
};

// Barra con la velocidad actual en porcentaje.
class SpeedMeter : public juce::Component
{
public:
    void setSpeed (float s) { speed = s; repaint(); }
    void paint (juce::Graphics&) override;

private:
    float speed = 1.0f;
};

// Dibuja la curva de frenado y un punto que se mueve en vivo sobre ella.
class CurveGraph : public juce::Component
{
public:
    void setParams (float finalSpeedPercent, float curvePercent)
    {
        finalSpeed = finalSpeedPercent * 0.01f;
        curve      = curvePercent * 0.01f;
    }
    void setLiveSpeed (float s) { live = s; }
    void paint (juce::Graphics&) override;

private:
    float finalSpeed = 0.0f, curve = 0.5f, live = 1.0f;
};

// ---------- ventana principal ----------

class TapeStopAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    explicit TapeStopAudioProcessorEditor (TapeStopAudioProcessor&);
    ~TapeStopAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& labelText, const juce::String& suffix);

    TapeStopAudioProcessor& audioProcessor;

    ReelComponent reels;
    SpeedMeter    meter;
    CurveGraph    graph;

    juce::TextButton stopButton { "FRENAR" };
    juce::Slider timeSlider, finalSlider, curveSlider;
    juce::Label  timeLabel, finalLabel, curveLabel;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    std::unique_ptr<ButtonAttachment> stopAttach;
    std::unique_ptr<SliderAttachment> timeAttach, finalAttach, curveAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeStopAudioProcessorEditor)
};
