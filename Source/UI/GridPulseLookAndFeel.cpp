#include "GridPulseLookAndFeel.h"
#include <cmath>

GridPulseLookAndFeel::GridPulseLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0e2029));
    setColour (juce::PopupMenu::textColourId, GridPulsePalette::textPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff1f4c5f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, GridPulsePalette::textPrimary);
    setColour (juce::ComboBox::arrowColourId, GridPulsePalette::textLabel);
    setColour (juce::Label::textColourId, GridPulsePalette::textPrimary);
}

juce::Font GridPulseLookAndFeel::makeFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

void GridPulseLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPosProportional,
                                             float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider& slider)
{
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float radius = std::min (static_cast<float> (width), static_cast<float> (height)) * 0.43f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const bool isLearning = static_cast<bool> (slider.getProperties().getWithDefault ("midiLearning", false));
    const bool isHighlighted = slider.isMouseOverOrDragging();

    // Subtle tick scale dots around outer arc
    const int numTicks = (radius > 20.0f) ? 11 : 7;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const float tx = cx + std::sin (tickAngle) * (radius + 5.0f);
        const float ty = cy - std::cos (tickAngle) * (radius + 5.0f);
        const bool lit = (t <= sliderPosProportional + 0.02f);
        g.setColour (lit ? GridPulsePalette::accentIce.withAlpha (0.70f)
                         : GridPulsePalette::textDim.withAlpha (0.45f));
        g.fillEllipse (tx - 1.0f, ty - 1.0f, 2.0f, 2.0f);
    }

    // MIDI Learn pulsing cyan halo
    if (isLearning)
    {
        g.setColour (GridPulsePalette::accentIce.withAlpha (0.28f));
        g.fillEllipse (cx - radius - 6.0f, cy - radius - 6.0f, (radius + 6.0f) * 2.0f, (radius + 6.0f) * 2.0f);
        g.setColour (GridPulsePalette::accentIce);
        g.drawEllipse (cx - radius - 3.5f, cy - radius - 3.5f, (radius + 3.5f) * 2.0f, (radius + 3.5f) * 2.0f, 1.8f);
    }

    // Recessed drop shadow
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (cx - radius + 1.0f, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    // Outer metallic chamfer collar
    {
        juce::ColourGradient rimGrad (juce::Colour (0xff4d606a), cx - radius * 0.5f, cy - radius,
                                      juce::Colour (0xff0c1216), cx + radius * 0.5f, cy + radius, false);
        g.setGradientFill (rimGrad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    }

    // Inner dark anodized machined cap
    const float capR = radius * 0.86f;
    {
        juce::ColourGradient capGrad (juce::Colour (0xff2b3339), cx - capR * 0.35f, cy - capR * 0.7f,
                                      juce::Colour (0xff101519), cx + capR * 0.4f, cy + capR * 0.8f, true);
        g.setGradientFill (capGrad);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    }

    // Brushed top specular highlight wedges (gives authentic hardware anodized knob sheen)
    {
        juce::Path sheen1, sheen2;
        sheen1.addPieSegment (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, -0.85f, -0.15f, 0.0f);
        sheen2.addPieSegment (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 2.30f, 3.00f, 0.0f);
        g.setColour (juce::Colours::white.withAlpha (isHighlighted ? 0.13f : 0.09f));
        g.fillPath (sheen1);
        g.fillPath (sheen2);
    }

    // Subtle concentric machined groove
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (cx - capR * 0.72f, cy - capR * 0.72f, capR * 1.44f, capR * 1.44f, 0.8f);

    // Subtle rim border
    g.setColour (isHighlighted ? GridPulsePalette::accentIce.withAlpha (0.65f)
                               : juce::Colour (0xff566e78).withAlpha (0.5f));
    g.drawEllipse (cx - radius + 0.6f, cy - radius + 0.6f, (radius - 0.6f) * 2.0f, (radius - 0.6f) * 2.0f, 1.0f);

    // Crisp bright pointer line
    const float sinA = std::sin (angle);
    const float cosA = std::cos (angle);
    const float pInner = capR * 0.24f;
    const float pOuter = capR * 0.94f;

    juce::Line<float> pointer (cx + sinA * pInner, cy - cosA * pInner,
                               cx + sinA * pOuter, cy - cosA * pOuter);

    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawLine (pointer.getStartX() + 0.6f, pointer.getStartY() + 0.9f,
                pointer.getEndX() + 0.6f,   pointer.getEndY() + 0.9f,
                std::max (2.0f, radius * 0.11f));

    g.setColour (isLearning ? GridPulsePalette::accentIce : juce::Colour (0xfff2f9fc));
    g.drawLine (pointer, std::max (1.8f, radius * 0.095f));
}

void GridPulseLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                 juce::Button& button,
                                                 const juce::Colour&,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.8f);
    const bool isOn = button.getToggleState();
    const bool isAmber = static_cast<bool> (button.getProperties().getWithDefault ("amberToggle", false));
    const bool isHeader = static_cast<bool> (button.getProperties().getWithDefault ("headerPill", false));
    const bool pulseCyan = static_cast<bool> (button.getProperties().getWithDefault ("pulseCyan", false));

    const float corner = isHeader ? bounds.getHeight() * 0.42f : 3.5f;

    if (isOn)
    {
        if (isAmber)
        {
            g.setColour (GridPulsePalette::accentAmber.withAlpha (0.28f));
            g.fillRoundedRectangle (bounds.expanded (1.5f), corner + 1.0f);

            juce::ColourGradient grad (juce::Colour (0xffffcb74), bounds.getX(), bounds.getY(),
                                       GridPulsePalette::accentAmber, bounds.getX(), bounds.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (bounds, corner);
            g.setColour (juce::Colour (0xffffdfb0));
            g.drawRoundedRectangle (bounds, corner, 1.0f);
        }
        else
        {
            g.setColour (GridPulsePalette::accentIce.withAlpha (0.22f));
            g.fillRoundedRectangle (bounds.expanded (1.5f), corner + 1.0f);

            juce::ColourGradient grad (GridPulsePalette::pillOnTop, bounds.getX(), bounds.getY(),
                                       GridPulsePalette::pillOnBottom, bounds.getX(), bounds.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (bounds, corner);
            g.setColour (juce::Colour (0xffd8f6ff));
            g.drawRoundedRectangle (bounds, corner, 1.0f);
        }
    }
    else
    {
        juce::ColourGradient grad (
            shouldDrawButtonAsDown ? juce::Colour (0xff0b1820)
                                   : (shouldDrawButtonAsHighlighted ? juce::Colour (0xff244354) : GridPulsePalette::pillOffTop),
            bounds.getX(), bounds.getY(),
            GridPulsePalette::pillOffBottom, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, corner);

        g.setColour (pulseCyan ? GridPulsePalette::accentIce
                               : (shouldDrawButtonAsHighlighted ? GridPulsePalette::accentIce.withAlpha (0.75f)
                                                                : GridPulsePalette::borderSteel));
        g.drawRoundedRectangle (bounds, corner, pulseCyan ? 1.5f : 1.0f);
    }
}

void GridPulseLookAndFeel::drawButtonText (juce::Graphics& g,
                                           juce::TextButton& button,
                                           bool, bool)
{
    const bool isOn = button.getToggleState();
    const bool isHeader = static_cast<bool> (button.getProperties().getWithDefault ("headerPill", false));
    const float fontSize = isHeader ? 11.0f : 9.5f;

    g.setFont (makeFont (fontSize, true));
    g.setColour (isOn ? juce::Colour (0xff081822) : GridPulsePalette::textLabel);
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (2, 0),
                      juce::Justification::centred, 1);
}

void GridPulseLookAndFeel::drawComboBox (juce::Graphics& g,
                                         int width, int height,
                                         bool, int, int, int, int,
                                         juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.8f, 0.8f, static_cast<float> (width) - 1.6f, static_cast<float> (height) - 1.6f);
    const float corner = bounds.getHeight() * 0.42f;

    juce::ColourGradient bg (juce::Colour (0xff1c3a48), bounds.getX(), bounds.getY(),
                             juce::Colour (0xff0d2029), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (box.isMouseOver() ? GridPulsePalette::accentIce.withAlpha (0.8f) : GridPulsePalette::borderSteel);
    g.drawRoundedRectangle (bounds, corner, 1.0f);

    // Subtle down chevron
    const float ax = bounds.getRight() - 16.0f;
    const float ay = bounds.getCentreY();
    juce::Path arrow;
    arrow.startNewSubPath (ax - 4.0f, ay - 2.0f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 4.0f, ay - 2.0f);
    g.setColour (GridPulsePalette::textLabel);
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void GridPulseLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (juce::Colour (0xff0c1e27));
    g.setColour (GridPulsePalette::borderSteel);
    g.drawRect (0, 0, width, height, 1);
}

void GridPulseLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                              bool isSeparator, bool isActive, bool isHighlighted,
                                              bool isTicked, bool,
                                              const juce::String& text, const juce::String& shortcutKeyText,
                                              const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (GridPulsePalette::dividerLine);
        g.fillRect (area.reduced (6, area.getHeight() / 2));
        return;
    }

    auto r = area.reduced (2, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (juce::Colour (0xff205368));
        g.fillRoundedRectangle (r.toFloat(), 3.0f);
    }

    g.setFont (makeFont (12.0f, isTicked));
    g.setColour (isActive ? (isTicked ? GridPulsePalette::accentIce : GridPulsePalette::textPrimary)
                          : GridPulsePalette::textDim);
    g.drawFittedText (text, r.reduced (10, 0), juce::Justification::centredLeft, 1);

    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour (GridPulsePalette::textMuted);
        g.setFont (makeFont (10.5f, false));
        g.drawFittedText (shortcutKeyText, r.reduced (10, 0), juce::Justification::centredRight, 1);
    }
}

void GridPulseLookAndFeel::drawRackScrew (juce::Graphics& g, float cx, float cy, float radius)
{
    // Recessed hole shadow
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (cx - radius - 1.5f, cy - radius - 1.5f, (radius + 1.5f) * 2.0f, (radius + 1.5f) * 2.0f);

    // Metallic domed screw head
    juce::ColourGradient grad (juce::Colour (0xffa3b0b8), cx - radius * 0.35f, cy - radius * 0.4f,
                               juce::Colour (0xff273036), cx + radius * 0.5f, cy + radius * 0.6f, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour (juce::Colour (0xff0d1216).withAlpha (0.75f));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 0.9f);

    // Phillips cross slot
    const float slot = radius * 0.56f;
    g.setColour (juce::Colour (0xff12181c));
    g.drawLine (cx - slot, cy - slot * 0.15f, cx + slot, cy + slot * 0.15f, 1.8f);
    g.drawLine (cx + slot * 0.15f, cy - slot, cx - slot * 0.15f, cy + slot, 1.8f);
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawLine (cx - slot * 0.8f, cy - slot * 0.15f - 1.0f, cx + slot * 0.6f, cy + slot * 0.15f - 1.0f, 0.7f);
}

void GridPulseLookAndFeel::drawSectionBox (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title)
{
    const float corner = 6.0f;

    // Slight dark inset wash
    g.setColour (juce::Colour (0x24061016));
    g.fillRoundedRectangle (bounds, corner);

    // Outer steel-cyan border
    g.setColour (GridPulsePalette::borderSteel.withAlpha (0.85f));
    g.drawRoundedRectangle (bounds, corner, 1.15f);

    // Top-left recessed section title cutout pill
    auto font = makeFont (10.0f, true).withExtraKerningFactor (0.14f);
    g.setFont (font);
    const float textW = std::ceil (juce::GlyphArrangement::getStringWidth (font, title)) + 16.0f;
    juce::Rectangle<float> pill (bounds.getX() + 14.0f, bounds.getY() - 8.5f, textW, 16.5f);

    g.setColour (juce::Colour (0xff0e222c));
    g.fillRoundedRectangle (pill, 4.0f);
    g.setColour (GridPulsePalette::borderSteel.withAlpha (0.85f));
    g.drawRoundedRectangle (pill, 4.0f, 1.0f);

    g.setColour (GridPulsePalette::textLabel);
    g.drawFittedText (title, pill.toNearestInt(), juce::Justification::centred, 1);
}

void GridPulseLookAndFeel::drawPillPanel (juce::Graphics& g, juce::Rectangle<float> bounds, bool glowCyan, bool glowAmber)
{
    const float corner = bounds.getHeight() * 0.42f;
    juce::ColourGradient grad (juce::Colour (0xff152b36), bounds.getX(), bounds.getY(),
                               juce::Colour (0xff0b1921), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds, corner);

    juce::Colour border = GridPulsePalette::borderSteel;
    if (glowAmber)
        border = GridPulsePalette::accentAmber;
    else if (glowCyan)
        border = GridPulsePalette::accentIce;

    g.setColour (border);
    g.drawRoundedRectangle (bounds, corner, (glowCyan || glowAmber) ? 1.4f : 1.0f);
}

void GridPulseLookAndFeel::drawLedDot (juce::Graphics& g, float cx, float cy, float radius, bool active, juce::Colour color)
{
    if (active)
    {
        g.setColour (color.withAlpha (0.35f));
        g.fillEllipse (cx - radius * 1.9f, cy - radius * 1.9f, radius * 3.8f, radius * 3.8f);
        g.setColour (color);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillEllipse (cx - radius * 0.4f, cy - radius * 0.45f, radius * 0.6f, radius * 0.6f);
    }
    else
    {
        g.setColour (juce::Colour (0xff172f3b));
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (GridPulsePalette::borderSubtle);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 0.8f);
    }
}
