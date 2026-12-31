#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace GridPulseParams
{
    // Canonical parameter IDs in exact VST3 registration order.
    // Indices 0..11 map 1-to-1 to Arturia MiniLab 3 (8 encoders + 4 faders)
    // and flstudio/MiniLab3Plugin_GridPulse.py.
    inline constexpr const char* cutoff     = "cutoff";      // 0  - Knob 1 (Arturia CC 74 / DAW CC 86)
    inline constexpr const char* resonance  = "resonance";   // 1  - Knob 2 (Arturia CC 71 / DAW CC 87)
    inline constexpr const char* envAmt     = "envAmt";      // 2  - Knob 3 (Arturia CC 76 / DAW CC 89)
    inline constexpr const char* decay      = "decay";       // 3  - Knob 4 (Arturia CC 77 / DAW CC 90)
    inline constexpr const char* shape      = "shape";       // 4  - Knob 5 (Arturia CC 93 / DAW CC 110)
    inline constexpr const char* detune     = "detune";      // 5  - Knob 6 (Arturia CC 18 / DAW CC 111)
    inline constexpr const char* warmth     = "warmth";      // 6  - Knob 7 (Arturia CC 19 / DAW CC 116)
    inline constexpr const char* pump       = "pump";        // 7  - Knob 8 (Arturia CC 16 / DAW CC 117)
    inline constexpr const char* subLevel   = "subLevel";    // 8  - Fader 1 (Arturia CC 82 / DAW CC 14)
    inline constexpr const char* reverbMix  = "reverbMix";   // 9  - Fader 2 (Arturia CC 83 / DAW CC 15)
    inline constexpr const char* delayMix   = "delayMix";    // 10 - Fader 3 (Arturia CC 85 / DAW CC 30)
    inline constexpr const char* outputGain = "outputGain";  // 11 - Fader 4 (Arturia CC 17 / DAW CC 31)

    inline constexpr const char* engineMode = "engineMode";  // 12 - SAW / FM / ORG
    inline constexpr const char* unisonMode = "unisonMode";  // 13 - 1V / 7V
    inline constexpr const char* glide      = "glide";       // 14 - ms
    inline constexpr const char* punch      = "punch";       // 15 - %
    inline constexpr const char* lowGain    = "lowGain";     // 16 - dB
    inline constexpr const char* lowFreq    = "lowFreq";     // 17 - Hz
    inline constexpr const char* highGain   = "highGain";    // 18 - dB
    inline constexpr const char* highFreq   = "highFreq";    // 19 - Hz
    inline constexpr const char* attack     = "attack";      // 20 - ms
    inline constexpr const char* release    = "release";     // 21 - ms
    inline constexpr const char* reverbMode = "reverbMode";  // 22 - CLUB / PLATE / HALL
    inline constexpr const char* spaceLoCut = "spaceLoCut";  // 23 - Hz
    inline constexpr const char* width      = "width";       // 24 - %
    inline constexpr const char* bypass     = "bypass";      // 25 - Bool (getBypassParameter)

    inline constexpr int kNumParameters = 26;
    inline constexpr int kNumMiniLabControls = 12;

    inline constexpr std::array<const char*, kNumParameters> kAllParamIDs = {
        cutoff, resonance, envAmt, decay, shape, detune, warmth, pump,
        subLevel, reverbMix, delayMix, outputGain,
        engineMode, unisonMode, glide, punch,
        lowGain, lowFreq, highGain, highFreq,
        attack, release, reverbMode, spaceLoCut, width, bypass
    };

    inline constexpr std::array<const char*, kNumMiniLabControls> kMiniLabLabels = {
        "Knob 1", "Knob 2", "Knob 3", "Knob 4",
        "Knob 5", "Knob 6", "Knob 7", "Knob 8",
        "Fader 1", "Fader 2", "Fader 3", "Fader 4"
    };

    inline constexpr std::array<const char*, kNumMiniLabControls> kMiniLabParamNames = {
        "Cutoff", "Resonance", "Filter Env", "Decay",
        "Shape", "Detune", "Warmth", "Club Pump",
        "Sub Level", "Reverb", "Delay", "Output"
    };

    inline constexpr std::array<int, kNumMiniLabControls> kArturiaCCs = {
        74, 71, 76, 77, 93, 18, 19, 16, 82, 83, 85, 17
    };

    inline constexpr std::array<int, kNumMiniLabControls> kDawCCs = {
        86, 87, 89, 90, 110, 111, 116, 117, 14, 15, 30, 31
    };

    inline int indexOfParam (const juce::String& paramID) noexcept
    {
        for (int i = 0; i < kNumParameters; ++i)
            if (paramID == kAllParamIDs[static_cast<size_t> (i)])
                return i;
        return -1;
    }

    inline juce::String formatHz (float value, int)
    {
        if (value >= 1000.0f)
            return juce::String (value / 1000.0f, value >= 10000.0f ? 1 : 2) + " kHz";
        return juce::String (juce::roundToInt (value)) + " Hz";
    }

    inline juce::String formatMs (float value, int)
    {
        if (value >= 1000.0f)
            return juce::String (value / 1000.0f, 2) + " s";
        if (value < 10.0f)
            return juce::String (value, 1) + " ms";
        return juce::String (juce::roundToInt (value)) + " ms";
    }

    inline juce::String formatPercent (float value, int)
    {
        return juce::String (juce::roundToInt (value)) + "%";
    }

    inline juce::String formatSignedPercent (float value, int)
    {
        const int rounded = juce::roundToInt (value);
        return (rounded > 0 ? "+" : "") + juce::String (rounded) + "%";
    }

    inline juce::String formatDb (float value, int)
    {
        if (std::abs (value) < 0.05f)
            return "0.0 dB";
        return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        // 0..11: Canonical MiniLab 3 mapped parameters
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { cutoff, 1 }, "Cutoff",
            juce::NormalisableRange<float> (20.0f, 20000.0f, 0.1f, 0.28f),
            12000.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatHz)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { resonance, 1 }, "Resonance",
            juce::NormalisableRange<float> (0.0f, 95.0f, 0.1f),
            18.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { envAmt, 1 }, "Filter Env",
            juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f),
            45.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatSignedPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { decay, 1 }, "Decay",
            juce::NormalisableRange<float> (15.0f, 2500.0f, 0.1f, 0.35f),
            320.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatMs)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { shape, 1 }, "Shape",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            35.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { detune, 1 }, "Detune",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            45.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { warmth, 1 }, "Warmth",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            22.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pump, 1 }, "Club Pump",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            25.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { subLevel, 1 }, "Sub Level",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            35.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { reverbMix, 1 }, "Reverb",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            30.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { delayMix, 1 }, "Delay",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            24.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { outputGain, 1 }, "Output",
            juce::NormalisableRange<float> (-18.0f, 6.0f, 0.1f),
            0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatDb)));

        // 12..25: Engine, dynamics, tone EQ, envelope, space & bypass
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { engineMode, 1 }, "Engine",
            juce::StringArray { "SAW", "FM", "ORG" }, 0));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { unisonMode, 1 }, "Unison",
            juce::StringArray { "1V", "7V" }, 1));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { glide, 1 }, "Glide",
            juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f, 0.5f),
            0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatMs)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { punch, 1 }, "Punch",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
            25.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { lowGain, 1 }, "Lows",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
            0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatDb)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { lowFreq, 1 }, "Low Freq",
            juce::NormalisableRange<float> (40.0f, 250.0f, 0.1f, 0.5f),
            100.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatHz)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { highGain, 1 }, "Highs",
            juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f),
            0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatDb)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { highFreq, 1 }, "High Freq",
            juce::NormalisableRange<float> (2000.0f, 16000.0f, 1.0f, 0.5f),
            10000.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatHz)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { attack, 1 }, "Attack",
            juce::NormalisableRange<float> (1.0f, 1500.0f, 0.1f, 0.3f),
            4.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatMs)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { release, 1 }, "Release",
            juce::NormalisableRange<float> (10.0f, 3000.0f, 0.1f, 0.35f),
            260.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatMs)));

        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { reverbMode, 1 }, "Reverb Mode",
            juce::StringArray { "CLUB", "PLATE", "HALL" }, 1));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { spaceLoCut, 1 }, "Space Lo Cut",
            juce::NormalisableRange<float> (80.0f, 1200.0f, 0.1f, 0.45f),
            280.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatHz)));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { width, 1 }, "Width",
            juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f),
            115.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction (formatPercent)));

        layout.add (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { bypass, 1 }, "Bypass", false));

        return layout;
    }
}
