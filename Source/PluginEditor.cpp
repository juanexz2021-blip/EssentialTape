#include "PluginEditor.h"

namespace
{
    const juce::Colour bgTop    { 0xff070b24 };
    const juce::Colour bgBottom { 0xff141c52 };
    const juce::Colour panel    { 0xff111845 };
    const juce::Colour panelHi  { 0xff1d2766 };
    const juce::Colour lilac    { 0xffb49cff };
    const juce::Colour navy     { 0xff0a0f2e };

    juce::Font makeFont (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
}

// =====================================================================
//  Carretes
// =====================================================================

void ReelComponent::drawReel (juce::Graphics& g, juce::Point<float> c, float r, float rotation)
{
    g.setColour (panelHi);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    g.setColour (lilac.withAlpha (0.55f));
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, juce::jmax (1.5f, r * 0.05f));

    // tres brazos
    for (int i = 0; i < 3; ++i)
    {
        const float a = rotation + (float) i * juce::MathConstants<float>::twoPi / 3.0f;
        const juce::Point<float> p1 (c.x + std::cos (a) * r * 0.30f, c.y + std::sin (a) * r * 0.30f);
        const juce::Point<float> p2 (c.x + std::cos (a) * r * 0.86f, c.y + std::sin (a) * r * 0.86f);

        g.setColour (lilac);
        g.drawLine (juce::Line<float> (p1, p2), juce::jmax (2.0f, r * 0.13f));
    }

    g.setColour (navy);
    g.fillEllipse (c.x - r * 0.28f, c.y - r * 0.28f, r * 0.56f, r * 0.56f);
    g.setColour (lilac);
    g.fillEllipse (c.x - r * 0.10f, c.y - r * 0.10f, r * 0.20f, r * 0.20f);
}

void ReelComponent::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.setColour (panel);
    g.fillRoundedRectangle (b, 12.0f);

    const float r  = juce::jmin (b.getHeight() * 0.34f, b.getWidth() * 0.20f);
    const float cy = b.getCentreY();
    const juce::Point<float> left  (b.getX() + b.getWidth() * 0.27f, cy);
    const juce::Point<float> right (b.getX() + b.getWidth() * 0.73f, cy);

    // cinta entre los carretes
    g.setColour (lilac.withAlpha (0.35f));
    g.drawLine (left.x, cy + r, right.x, cy + r, 2.0f);
    g.drawLine (left.x, cy - r, right.x, cy - r, 2.0f);

    drawReel (g, left,  r, angle);
    drawReel (g, right, r, angle);
}

// =====================================================================
//  Medidor de velocidad
// =====================================================================

void SpeedMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.setColour (panel);
    g.fillRoundedRectangle (b, 10.0f);

    auto inner = b.reduced (12.0f, 8.0f);
    auto textArea = inner.removeFromTop (inner.getHeight() * 0.5f);

    g.setColour (lilac.withAlpha (0.7f));
    g.setFont (makeFont (juce::jmax (11.0f, textArea.getHeight() * 0.7f), true));
    g.drawText ("VELOCIDAD", textArea.toNearestInt(), juce::Justification::centredLeft);

    g.setColour (juce::Colours::white);
    g.drawText (juce::String (juce::roundToInt (speed * 100.0f)) + " %",
                textArea.toNearestInt(), juce::Justification::centredRight);

    auto bar = inner.withTrimmedTop (4.0f);
    g.setColour (navy);
    g.fillRoundedRectangle (bar, bar.getHeight() * 0.5f);

    const float w = juce::jlimit (0.0f, 1.0f, speed) * bar.getWidth();
    if (w > 1.0f)
    {
        g.setGradientFill (juce::ColourGradient (lilac.withAlpha (0.6f), bar.getX(), 0.0f,
                                                 lilac, bar.getRight(), 0.0f, false));
        g.fillRoundedRectangle (bar.withWidth (w), bar.getHeight() * 0.5f);
    }
}

// =====================================================================
//  Grafica de la curva
// =====================================================================

void CurveGraph::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    g.setColour (panel);
    g.fillRoundedRectangle (b, 12.0f);

    g.setColour (lilac.withAlpha (0.7f));
    g.setFont (makeFont (12.0f, true));
    g.drawText ("CURVA DE FRENADO", b.reduced (12.0f, 8.0f).removeFromTop (16.0f).toNearestInt(),
                juce::Justification::centredLeft);

    auto plot = b.reduced (16.0f, 14.0f).withTrimmedTop (22.0f).withTrimmedBottom (14.0f);

    // cuadricula
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    for (int i = 0; i <= 4; ++i)
    {
        const float x = plot.getX() + plot.getWidth()  * (float) i / 4.0f;
        const float y = plot.getY() + plot.getHeight() * (float) i / 4.0f;
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 1.0f);
        g.drawLine (plot.getX(), y, plot.getRight(), y, 1.0f);
    }

    const double gamma = std::pow (2.0, ((double) curve - 0.5) * 4.0);

    auto pointAt = [&] (double t)
    {
        const double v = 1.0 + ((double) finalSpeed - 1.0) * std::pow (t, gamma);
        return juce::Point<float> (plot.getX() + (float) t * plot.getWidth(),
                                   plot.getBottom() - (float) v * plot.getHeight());
    };

    juce::Path line;
    line.startNewSubPath (pointAt (0.0));
    for (int i = 1; i <= 80; ++i)
        line.lineTo (pointAt ((double) i / 80.0));

    juce::Path area (line);
    area.lineTo (plot.getRight(), plot.getBottom());
    area.lineTo (plot.getX(), plot.getBottom());
    area.closeSubPath();

    g.setGradientFill (juce::ColourGradient (lilac.withAlpha (0.30f), 0.0f, plot.getY(),
                                             lilac.withAlpha (0.0f),  0.0f, plot.getBottom(), false));
    g.fillPath (area);

    g.setColour (lilac);
    g.strokePath (line, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // punto en vivo: busca en que parte de la curva esta la velocidad actual
    if (live < 0.999f && std::abs (1.0f - finalSpeed) > 1e-4f)
    {
        const double shape = juce::jlimit (0.0, 1.0, ((double) live - 1.0) / ((double) finalSpeed - 1.0));
        const auto p = pointAt (std::pow (shape, 1.0 / gamma));

        g.setColour (lilac.withAlpha (0.25f));
        g.fillEllipse (p.x - 10.0f, p.y - 10.0f, 20.0f, 20.0f);
        g.setColour (juce::Colours::white);
        g.fillEllipse (p.x - 5.0f, p.y - 5.0f, 10.0f, 10.0f);
    }

    g.setColour (lilac.withAlpha (0.5f));
    g.setFont (makeFont (11.0f));
    g.drawText ("tiempo", juce::Rectangle<float> (plot.getX(), plot.getBottom() + 1.0f, plot.getWidth(), 13.0f).toNearestInt(),
                juce::Justification::centredRight);
}

// =====================================================================
//  Ventana principal
// =====================================================================

TapeStopAudioProcessorEditor::TapeStopAudioProcessorEditor (TapeStopAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    addAndMakeVisible (reels);
    addAndMakeVisible (meter);
    addAndMakeVisible (graph);

    stopButton.setClickingTogglesState (true);
    stopButton.setColour (juce::TextButton::buttonColourId,   panelHi);
    stopButton.setColour (juce::TextButton::buttonOnColourId, lilac);
    stopButton.setColour (juce::TextButton::textColourOffId,  juce::Colours::white);
    stopButton.setColour (juce::TextButton::textColourOnId,   navy);
    addAndMakeVisible (stopButton);

    setupKnob (timeSlider,  timeLabel,  "TIEMPO",     " ms");
    setupKnob (finalSlider, finalLabel, "VEL. FINAL", " %");
    setupKnob (curveSlider, curveLabel, "CURVA",      " %");

    stopAttach  = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "stop",       stopButton);
    timeAttach  = std::make_unique<SliderAttachment> (audioProcessor.apvts, "time",       timeSlider);
    finalAttach = std::make_unique<SliderAttachment> (audioProcessor.apvts, "finalSpeed", finalSlider);
    curveAttach = std::make_unique<SliderAttachment> (audioProcessor.apvts, "curve",      curveSlider);

    setResizable (true, true);
    setResizeLimits (560, 380, 1200, 800);
    getConstrainer()->setFixedAspectRatio (600.0 / 420.0);
    setSize (720, 504);

    timerCallback();
    startTimerHz (30);
}

TapeStopAudioProcessorEditor::~TapeStopAudioProcessorEditor()
{
    stopTimer();
}

void TapeStopAudioProcessorEditor::timerCallback()
{
    const float speed = audioProcessor.getCurrentSpeed();

    reels.setSpeed (speed);
    reels.advance();
    meter.setSpeed (speed);

    graph.setParams (finalSlider.getValue(), curveSlider.getValue());
    graph.setLiveSpeed (speed);
    graph.repaint();
}

void TapeStopAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l,
                                              const juce::String& labelText, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 22);
    s.setTextValueSuffix (suffix);
    s.setColour (juce::Slider::rotarySliderFillColourId,    lilac);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, panelHi);
    s.setColour (juce::Slider::thumbColourId,               juce::Colours::white);
    s.setColour (juce::Slider::textBoxTextColourId,         juce::Colours::white);
    s.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (labelText, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, lilac);
    l.setFont (makeFont (13.0f, true));
    addAndMakeVisible (l);
}

void TapeStopAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    const float s = (float) getHeight() / 420.0f;

    auto header = getLocalBounds().reduced (juce::roundToInt (20.0f * s)).removeFromTop (juce::roundToInt (44.0f * s));

    g.setColour (lilac);
    g.setFont (makeFont (30.0f * s, true));
    g.drawText ("ESSENTIAL TAPE", header, juce::Justification::centredLeft);

    g.setColour (lilac.withAlpha (0.6f));
    g.setFont (makeFont (13.0f * s));
    g.drawText ("By Kzeres", header, juce::Justification::centredRight);
}

void TapeStopAudioProcessorEditor::resized()
{
    const float s   = (float) getHeight() / 420.0f;
    const int  gap  = juce::roundToInt (12.0f * s);

    auto area = getLocalBounds().reduced (juce::roundToInt (20.0f * s));
    area.removeFromTop (juce::roundToInt (44.0f * s) + gap);

    // fila de abajo: boton + 3 perillas
    auto controls = area.removeFromBottom (juce::roundToInt (area.getHeight() * 0.42f));
    area.removeFromBottom (gap);

    // arriba: carretes + medidor a la izquierda, curva a la derecha
    auto leftCol = area.removeFromLeft (area.getWidth() / 2 - gap / 2);
    area.removeFromLeft (gap);

    meter.setBounds (leftCol.removeFromBottom (juce::roundToInt (56.0f * s)));
    leftCol.removeFromBottom (gap);
    reels.setBounds (leftCol);
    graph.setBounds (area);

    stopButton.setBounds (controls.removeFromLeft (juce::roundToInt (controls.getWidth() * 0.26f)).reduced (0, juce::roundToInt (controls.getHeight() * 0.18f)));
    controls.removeFromLeft (gap);

    const int w = controls.getWidth() / 3;

    auto place = [&] (juce::Label& l, juce::Slider& sl)
    {
        auto col = controls.removeFromLeft (w);
        l.setBounds (col.removeFromTop (juce::roundToInt (22.0f * s)));
        sl.setBounds (col.reduced (2));
    };

    place (timeLabel,  timeSlider);
    place (finalLabel, finalSlider);
    place (curveLabel, curveSlider);
}
