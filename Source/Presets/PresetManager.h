#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

struct GridPulsePreset
{
    const char* name;
    const char* category;

    // 0..11 MiniLab 3 mapped params
    float cutoff;
    float resonance;
    float envAmt;
    float decay;
    float shape;
    float detune;
    float warmth;
    float pump;
    float subLevel;
    float reverbMix;
    float delayMix;
    float outputGain;

    // 12..24 Engine, dynamics, tone EQ, env, space
    int engineMode;   // 0: SAW, 1: FM, 2: ORG
    int unisonMode;   // 0: 1V, 1: 7V
    float glide;
    float punch;
    float lowGain;
    float lowFreq;
    float highGain;
    float highFreq;
    float attack;
    float release;
    int reverbMode;   // 0: CLUB, 1: PLATE, 2: HALL
    float spaceLoCut;
    float width;
};

class PresetManager
{
public:
    static constexpr int kNumPresets = 24;

    static const std::array<GridPulsePreset, kNumPresets>& getPresets() noexcept;
    static const GridPulsePreset& getPreset (int index) noexcept;
    static void applyPreset (juce::AudioProcessorValueTreeState& apvts, int index);
};
