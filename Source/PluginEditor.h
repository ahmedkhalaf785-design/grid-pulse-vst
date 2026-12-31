#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/GridPulseLookAndFeel.h"
#include "UI/HardwareWidgets.h"
#include <vector>

class GridPulseAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit GridPulseAudioProcessorEditor (GridPulseAudioProcessor& p);
    ~GridPulseAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildBrushedBackground (int width, int height);
    void updateToggleStatesFromParams();
    void setChoiceParam (const char* paramID, int choiceIndex);
    void toggleMiniLabOverlay();
    void drawMiniLabOverlay (juce::Graphics& g);

    GridPulseAudioProcessor& processor;
    GridPulseLookAndFeel lnf;

    juce::Image brushedBg;

    // Header controls
    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    juce::TextButton miniLabBtn { "MINILAB" };
    juce::TextButton bypassBtn { "BYPASS" };

    // MiniLab 3 Overlay controls
    bool miniLabOverlayVisible = false;
    juce::TextButton overlayAutoMapBtn { "AUTO-MAP: ON" };
    juce::TextButton overlayModeBtn { "MODE: ABS" };
    juce::TextButton overlayResetBtn { "RESET DEFAULTS" };
    juce::TextButton overlayCloseBtn { "CLOSE" };

    // Meters
    VerticalStereoMeter inMeter { "SYNTH" };
    VerticalStereoMeter outMeter { "OUT" };
    HorizontalGrMeter punchGrMeter { "PUNCH" };
    HorizontalGrMeter pumpGrMeter { "PUMP" };

    // Row 1: OSC ENGINE toggles
    juce::TextButton engSawBtn { "SAW" };
    juce::TextButton engFmBtn  { "FM" };
    juce::TextButton engOrgBtn { "ORG" };
    juce::TextButton uni1vBtn  { "1V" };
    juce::TextButton uni7vBtn  { "7V" };

    // Row 3: AMP ENV & SPACE toggles
    juce::TextButton atkSnapBtn { "SNAP" };
    juce::TextButton atkPadBtn  { "PAD" };
    juce::TextButton revClubBtn  { "CLUB" };
    juce::TextButton revPlateBtn { "PLATE" };
    juce::TextButton revHallBtn  { "HALL" };

    // Knobs
    HardwareKnob shapeKnob, detuneKnob, subKnob, glideKnob;
    HardwareKnob punchKnob, pumpKnob;
    HardwareKnob cutoffKnob, resoKnob, envAmtKnob, decayKnob;
    HardwareKnob lowsKnob, lowFreqKnob, highsKnob, highFreqKnob;
    HardwareKnob releaseKnob, warmthKnob;
    HardwareKnob reverbKnob, delayKnob, loCutKnob, widthKnob;
    HardwareKnob outputKnob;

    std::vector<HardwareKnob*> allKnobs;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::unique_ptr<ButtonAttachment> bypassAttachment;

    // Layout rects cached for painting section borders, dividers & LEDs
    juce::Rectangle<float> faceplateRect;
    juce::Rectangle<float> oscBox, dynBox, filterBox, ampBox, warmBox, spaceBox, outBox;
    juce::Rectangle<float> footerLeftPill, footerRightPill;
    juce::Rectangle<float> overlayPanelRect;

    // Animated telemetry snapshot
    bool activeLedOn = false;
    bool subLockLedOn = false;
    bool limitingLedOn = false;
    float displayedBpm = 126.0f;
    bool ccFlashOn = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GridPulseAudioProcessorEditor)
};
