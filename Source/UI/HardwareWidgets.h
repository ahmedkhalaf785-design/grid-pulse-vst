#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../MIDI/MiniLabMapper.h"
#include "GridPulseLookAndFeel.h"

class HardwareKnob : public juce::Slider
{
public:
    HardwareKnob (const juce::String& labelText,
                  const juce::String& paramID,
                  juce::AudioProcessorValueTreeState& apvts,
                  MiniLabMapper& mapper,
                  bool largeKnob = true);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void setLearningVisual (bool learning);

    const juce::String& getLabelText() const noexcept { return label; }
    int getParamIndex() const noexcept { return paramIndex; }
    bool isLarge() const noexcept { return isLargeKnob; }

private:
    juce::String label;
    juce::String paramId;
    int paramIndex = -1;
    bool isLargeKnob = true;
    juce::AudioProcessorValueTreeState& state;
    MiniLabMapper& miniLab;
};

class VerticalStereoMeter : public juce::Component
{
public:
    explicit VerticalStereoMeter (const juce::String& topLabel);

    void setLevels (float peakL, float peakR);
    void paint (juce::Graphics& g) override;

private:
    juce::String title;
    float levelL = 0.0f;
    float levelR = 0.0f;
    float holdL = 0.0f;
    float holdR = 0.0f;
    int holdDecayL = 0;
    int holdDecayR = 0;
};

class HorizontalGrMeter : public juce::Component
{
public:
    explicit HorizontalGrMeter (const juce::String& labelText);

    void setGainReductionDb (float grDb);
    void paint (juce::Graphics& g) override;

private:
    juce::String label;
    float grValueDb = 0.0f;
};
