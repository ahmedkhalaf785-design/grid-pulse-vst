#include "HardwareWidgets.h"
#include "../Parameters.h"
#include <cmath>

HardwareKnob::HardwareKnob (const juce::String& labelText,
                              const juce::String& paramID,
                              juce::AudioProcessorValueTreeState& apvts,
                              MiniLabMapper& mapper,
                              bool largeKnob)
    : label (labelText),
      paramId (paramID),
      paramIndex (GridPulseParams::indexOfParam (paramID)),
      isLargeKnob (largeKnob),
      state (apvts),
      miniLab (mapper)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                         juce::MathConstants<float>::pi * 2.75f,
                         true);
    setDoubleClickReturnValue (true, 0.0);
    setVelocityBasedMode (false);

    if (auto* param = state.getParameter (paramId))
        setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void HardwareKnob::setLearningVisual (bool learning)
{
    const bool prev = static_cast<bool> (getProperties().getWithDefault ("midiLearning", false));
    if (prev != learning)
    {
        getProperties().set ("midiLearning", learning);
        repaint();
    }
}

void HardwareKnob::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    const float labelH = isLargeKnob ? 15.0f : 12.0f;
    const float valueH = isLargeKnob ? 14.0f : 12.0f;

    // Top label
    auto labelRect = bounds.removeFromTop (static_cast<int> (labelH));
    g.setFont (GridPulseLookAndFeel::makeFont (isLargeKnob ? 10.5f : 9.0f, true).withExtraKerningFactor (0.06f));
    g.setColour (GridPulsePalette::textLabel);
    g.drawFittedText (label, labelRect, juce::Justification::centred, 1);

    // Bottom readout value
    auto valRect = bounds.removeFromBottom (static_cast<int> (valueH));
    juce::String valueText;
    if (auto* param = state.getParameter (paramId))
        valueText = param->getCurrentValueAsText();

    const bool isLearning = static_cast<bool> (getProperties().getWithDefault ("midiLearning", false));
    g.setFont (GridPulseLookAndFeel::makeFont (isLargeKnob ? 10.5f : 9.2f, false));
    g.setColour (isLearning ? GridPulsePalette::accentIce : GridPulsePalette::textPrimary.withAlpha (0.90f));
    g.drawFittedText (isLearning ? "MOVE KNOB" : valueText, valRect, juce::Justification::centred, 1);

    // Rotary cap centered in remaining bounds
    const float pos = static_cast<float> (valueToProportionOfLength (getValue()));
    const auto rotaryParams = getRotaryParameters();
    getLookAndFeel().drawRotarySlider (g,
                                       bounds.getX(), bounds.getY(),
                                       bounds.getWidth(), bounds.getHeight(),
                                       pos,
                                       rotaryParams.startAngleRadians,
                                       rotaryParams.endAngleRadians,
                                       *this);
}

void HardwareKnob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        juce::PopupMenu menu;
        const juce::String assigned = miniLab.getMappingDescription (paramIndex);
        menu.addSectionHeader (label + "  [" + assigned + "]");
        menu.addItem (1, "MIDI Learn (Move MiniLab 3 Knob / Fader)");
        menu.addItem (2, "Clear MIDI CC Assignment");
        menu.addSeparator();
        menu.addItem (3, "Reset to Default");

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [this] (int result)
                            {
                                if (result == 1)
                                    miniLab.startMidiLearn (paramIndex);
                                else if (result == 2)
                                    miniLab.clearMappingsForParam (paramIndex);
                                else if (result == 3)
                                {
                                    if (auto* param = state.getParameter (paramId))
                                        param->setValueNotifyingHost (param->getDefaultValue());
                                }
                            });
        return;
    }

    // Shift-drag fine adjustment
    setMouseDragSensitivity (e.mods.isShiftDown() ? 420 : 150);
    juce::Slider::mouseDown (e);
}

// =========================================================================

VerticalStereoMeter::VerticalStereoMeter (const juce::String& topLabel)
    : title (topLabel)
{
}

void VerticalStereoMeter::setLevels (float peakL, float peakR)
{
    levelL = juce::jlimit (0.0f, 1.2f, peakL);
    levelR = juce::jlimit (0.0f, 1.2f, peakR);

    if (levelL >= holdL) { holdL = levelL; holdDecayL = 22; }
    else if (holdDecayL > 0) --holdDecayL;
    else holdL *= 0.92f;

    if (levelR >= holdR) { holdR = levelR; holdDecayR = 22; }
    else if (holdDecayR > 0) --holdDecayR;
    else holdR *= 0.92f;

    repaint();
}

void VerticalStereoMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Recessed meter housing
    g.setColour (juce::Colour (0xff0a171f));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (GridPulsePalette::borderSteel.withAlpha (0.85f));
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    // Top label
    auto inner = bounds.reduced (3.0f, 4.0f);
    auto topRect = inner.removeFromTop (15.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (9.0f, true).withExtraKerningFactor (0.08f));
    g.setColour (GridPulsePalette::textLabel);
    g.drawFittedText (title, topRect.toNearestInt(), juce::Justification::centred, 1);

    // Bottom -INF label
    auto botRect = inner.removeFromBottom (15.0f);
    g.setFont (GridPulseLookAndFeel::makeFont (8.2f, false));
    g.setColour (GridPulsePalette::textMuted);
    g.drawFittedText ("-INF", botRect.toNearestInt(), juce::Justification::centred, 1);

    auto meterArea = inner.reduced (2.0f, 4.0f);
    const float gapX = 3.0f;
    const float colW = (meterArea.getWidth() - gapX) * 0.5f;

    constexpr int numSegs = 26;
    const float segStep = meterArea.getHeight() / static_cast<float> (numSegs);
    const float segH = std::max (2.0f, segStep - 2.2f);

    auto toDbNorm = [] (float linear) -> float
    {
        if (linear <= 0.0001f)
            return 0.0f;
        const float db = juce::Decibels::gainToDecibels (linear);
        return juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f);
    };

    const float normL = toDbNorm (levelL);
    const float normR = toDbNorm (levelR);
    const int holdSegL = juce::roundToInt (toDbNorm (holdL) * (numSegs - 1));
    const int holdSegR = juce::roundToInt (toDbNorm (holdR) * (numSegs - 1));

    for (int i = 0; i < numSegs; ++i)
    {
        const float frac = static_cast<float> (i + 1) / static_cast<float> (numSegs);
        const float y = meterArea.getBottom() - static_cast<float> (i + 1) * segStep + 1.0f;

        juce::Colour onCol = (frac > 0.90f) ? GridPulsePalette::accentRed
                           : (frac > 0.74f) ? GridPulsePalette::accentAmber
                           : (frac > 0.40f) ? GridPulsePalette::meterCyanHigh
                                            : GridPulsePalette::meterCyanLow;

        const bool litL = (frac <= normL + 0.005f) || (holdL > 0.005f && i == holdSegL);
        const bool litR = (frac <= normR + 0.005f) || (holdR > 0.005f && i == holdSegR);

        g.setColour (litL ? onCol : GridPulsePalette::meterOff);
        g.fillRoundedRectangle (meterArea.getX(), y, colW, segH, 1.2f);

        g.setColour (litR ? onCol : GridPulsePalette::meterOff);
        g.fillRoundedRectangle (meterArea.getX() + colW + gapX, y, colW, segH, 1.2f);
    }
}

// =========================================================================

HorizontalGrMeter::HorizontalGrMeter (const juce::String& labelText)
    : label (labelText)
{
}

void HorizontalGrMeter::setGainReductionDb (float grDb)
{
    grValueDb = juce::jlimit (0.0f, 18.0f, grDb);
    repaint();
}

void HorizontalGrMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    auto textRow = bounds.removeFromTop (14);

    g.setFont (GridPulseLookAndFeel::makeFont (8.8f, true));
    g.setColour (GridPulsePalette::textMuted);
    g.drawFittedText (label, textRow, juce::Justification::centredLeft, 1);

    g.setFont (GridPulseLookAndFeel::makeFont (8.8f, false));
    g.setColour (grValueDb > 0.2f ? GridPulsePalette::accentAmber : GridPulsePalette::textLabel);
    g.drawFittedText (juce::String (grValueDb, 1) + " dB", textRow, juce::Justification::centredRight, 1);

    auto barArea = bounds.toFloat().reduced (0.0f, 2.0f);
    constexpr int numSegs = 12;
    const float gap = 2.5f;
    const float segW = (barArea.getWidth() - gap * (numSegs - 1)) / static_cast<float> (numSegs);
    const int litCount = juce::roundToInt ((grValueDb / 14.0f) * numSegs);

    // Light right-to-left or left-to-right like studio GR bar (left-to-right with amber/red top)
    for (int i = 0; i < numSegs; ++i)
    {
        const float x = barArea.getX() + static_cast<float> (i) * (segW + gap);
        const bool lit = (i < litCount);
        juce::Colour c = (i >= 9) ? GridPulsePalette::accentRed
                       : (i >= 5) ? GridPulsePalette::accentAmber
                                  : GridPulsePalette::accentCyan;
        g.setColour (lit ? c : juce::Colour (0xff152933));
        g.fillRoundedRectangle (x, barArea.getY(), segW, barArea.getHeight(), 1.5f);
        g.setColour (GridPulsePalette::borderSubtle.withAlpha (0.5f));
        g.drawRoundedRectangle (x, barArea.getY(), segW, barArea.getHeight(), 1.5f, 0.5f);
    }
}
