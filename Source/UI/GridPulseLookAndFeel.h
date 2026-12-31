#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace GridPulsePalette
{
    inline const juce::Colour bezelOuter     { 0xff161b20 };
    inline const juce::Colour bezelMid       { 0xff283138 };
    inline const juce::Colour bezelHighlight { 0xff465560 };

    inline const juce::Colour panelTop       { 0xff18323e };
    inline const juce::Colour panelMid       { 0xff112631 };
    inline const juce::Colour panelBottom    { 0xff0c1c25 };
    inline const juce::Colour panelInset     { 0xff0b1a23 };

    inline const juce::Colour borderSteel    { 0xff426d7d };
    inline const juce::Colour borderSubtle   { 0xff2c4e5b };
    inline const juce::Colour dividerLine    { 0xff24424f };

    inline const juce::Colour textPrimary    { 0xffeef6fa };
    inline const juce::Colour textLabel      { 0xffd0e3eb };
    inline const juce::Colour textMuted      { 0xff7da0ae };
    inline const juce::Colour textDim        { 0xff5a7b89 };

    inline const juce::Colour accentIce      { 0xff8fe0fb };
    inline const juce::Colour accentCyan     { 0xff3cb5d4 };
    inline const juce::Colour accentAmber    { 0xfff5a236 };
    inline const juce::Colour accentRed      { 0xffe85242 };

    inline const juce::Colour meterOff       { 0xff122833 };
    inline const juce::Colour meterCyanLow   { 0xff2b8ea5 };
    inline const juce::Colour meterCyanHigh  { 0xff7be2f6 };

    inline const juce::Colour pillOffTop     { 0xff1b3340 };
    inline const juce::Colour pillOffBottom  { 0xff11242d };
    inline const juce::Colour pillOnTop      { 0xffbceeff };
    inline const juce::Colour pillOnBottom   { 0xff6fc5e8 };
}

class GridPulseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GridPulseLookAndFeel();

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText (juce::Graphics& g,
                         juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                            bool isSeparator, bool isActive, bool isHighlighted,
                            bool isTicked, bool hasSubMenu,
                            const juce::String& text, const juce::String& shortcutKeyText,
                            const juce::Drawable* icon, const juce::Colour* textColour) override;

    static juce::Font makeFont (float height, bool bold = false);
    static void drawRackScrew (juce::Graphics& g, float cx, float cy, float radius);
    static void drawSectionBox (juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& title);
    static void drawPillPanel (juce::Graphics& g, juce::Rectangle<float> bounds, bool glowCyan = false, bool glowAmber = false);
    static void drawLedDot (juce::Graphics& g, float cx, float cy, float radius, bool active, juce::Colour color);
};
