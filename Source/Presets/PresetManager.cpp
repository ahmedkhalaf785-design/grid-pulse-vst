#include "PresetManager.h"
#include "../Parameters.h"

namespace
{
    constexpr std::array<GridPulsePreset, PresetManager::kNumPresets> kFactoryPresets = {{
        // ==================== TRANCE (0..7) ====================
        // name, category, cutoff, res, envAmt, decay, shape, detune, warmth, pump, sub, rev, dly, out,
        // eng, uni, glide, punch, lowG, lowF, highG, highF, atk, rel, revMode, spaceLo, width
        { "TRANCE - Uplifting Supersaw", "TRANCE",
          11500.0f, 16.0f, 32.0f, 480.0f, 22.0f, 72.0f, 24.0f, 34.0f, 32.0f, 46.0f, 32.0f, -1.5f,
          0, 1, 0.0f, 28.0f, 1.5f, 90.0f, 3.2f, 11000.0f, 6.0f, 420.0f, 2, 300.0f, 148.0f },

        { "TRANCE - Euphoric Pluck", "TRANCE",
          680.0f, 26.0f, 78.0f, 210.0f, 34.0f, 56.0f, 18.0f, 22.0f, 18.0f, 42.0f, 44.0f, 0.0f,
          0, 1, 0.0f, 38.0f, -1.0f, 110.0f, 2.8f, 9500.0f, 2.0f, 190.0f, 2, 340.0f, 138.0f },

        { "TRANCE - Psy Rolling Bass", "TRANCE",
          290.0f, 38.0f, 72.0f, 145.0f, 12.0f, 10.0f, 36.0f, 42.0f, 76.0f, 6.0f, 4.0f, 0.8f,
          0, 0, 14.0f, 52.0f, 3.5f, 75.0f, 1.2f, 6500.0f, 1.5f, 80.0f, 0, 420.0f, 82.0f },

        { "TRANCE - Cathedral Pad", "TRANCE",
          3400.0f, 14.0f, 26.0f, 1100.0f, 30.0f, 84.0f, 30.0f, 46.0f, 28.0f, 68.0f, 30.0f, -2.0f,
          0, 1, 0.0f, 12.0f, 0.5f, 105.0f, 2.2f, 12000.0f, 340.0f, 1400.0f, 2, 260.0f, 165.0f },

        { "TRANCE - Acid 303 Squelch", "TRANCE",
          420.0f, 74.0f, 86.0f, 240.0f, 48.0f, 0.0f, 58.0f, 24.0f, 45.0f, 18.0f, 28.0f, 0.2f,
          0, 0, 42.0f, 44.0f, 2.0f, 85.0f, 1.5f, 7500.0f, 2.0f, 110.0f, 0, 380.0f, 105.0f },

        { "TRANCE - Big Room Anthem", "TRANCE",
          14000.0f, 14.0f, 24.0f, 520.0f, 42.0f, 88.0f, 38.0f, 48.0f, 42.0f, 52.0f, 36.0f, -1.8f,
          0, 1, 0.0f, 48.0f, 2.2f, 95.0f, 3.8f, 10500.0f, 3.0f, 360.0f, 2, 320.0f, 158.0f },

        { "TRANCE - Progressive Arp", "TRANCE",
          950.0f, 32.0f, 68.0f, 175.0f, 28.0f, 40.0f, 20.0f, 28.0f, 24.0f, 38.0f, 52.0f, -0.5f,
          1, 1, 0.0f, 32.0f, 0.0f, 120.0f, 2.5f, 8800.0f, 2.0f, 210.0f, 1, 350.0f, 134.0f },

        { "TRANCE - Dream Sub Lead", "TRANCE",
          4600.0f, 20.0f, 44.0f, 560.0f, 18.0f, 62.0f, 26.0f, 30.0f, 54.0f, 56.0f, 40.0f, -1.2f,
          0, 1, 18.0f, 24.0f, 2.4f, 82.0f, 2.0f, 11500.0f, 12.0f, 480.0f, 2, 280.0f, 145.0f },

        // ==================== HOUSE (8..15) ====================
        { "HOUSE - Classic M1 Organ", "HOUSE",
          7200.0f, 10.0f, 28.0f, 260.0f, 42.0f, 24.0f, 28.0f, 20.0f, 40.0f, 24.0f, 16.0f, 0.2f,
          2, 1, 0.0f, 42.0f, 2.0f, 110.0f, 1.8f, 8500.0f, 2.0f, 165.0f, 0, 260.0f, 118.0f },

        { "HOUSE - Deep Chord Stab", "HOUSE",
          1150.0f, 22.0f, 58.0f, 310.0f, 56.0f, 34.0f, 40.0f, 36.0f, 36.0f, 44.0f, 36.0f, -0.4f,
          2, 1, 0.0f, 30.0f, 2.8f, 100.0f, 0.5f, 7500.0f, 5.0f, 290.0f, 1, 240.0f, 128.0f },

        { "HOUSE - Piano House Lead", "HOUSE",
          9500.0f, 12.0f, 38.0f, 390.0f, 76.0f, 28.0f, 32.0f, 32.0f, 22.0f, 36.0f, 24.0f, -0.6f,
          2, 1, 0.0f, 46.0f, 1.0f, 120.0f, 3.0f, 9800.0f, 2.0f, 280.0f, 1, 280.0f, 130.0f },

        { "HOUSE - Warm Sub Bass", "HOUSE",
          380.0f, 18.0f, 42.0f, 280.0f, 15.0f, 8.0f, 34.0f, 26.0f, 88.0f, 8.0f, 0.0f, 1.2f,
          2, 0, 12.0f, 36.0f, 4.2f, 70.0f, -1.5f, 6000.0f, 3.0f, 130.0f, 0, 350.0f, 65.0f },

        { "HOUSE - Disco Funk Synth", "HOUSE",
          2400.0f, 34.0f, 66.0f, 260.0f, 62.0f, 46.0f, 30.0f, 44.0f, 30.0f, 28.0f, 26.0f, -0.5f,
          0, 1, 0.0f, 38.0f, 1.5f, 105.0f, 2.6f, 10000.0f, 3.0f, 195.0f, 1, 300.0f, 136.0f },

        { "HOUSE - Soulful Pad Swell", "HOUSE",
          2800.0f, 12.0f, 22.0f, 980.0f, 48.0f, 52.0f, 44.0f, 38.0f, 24.0f, 58.0f, 22.0f, -1.4f,
          2, 1, 0.0f, 16.0f, 1.2f, 115.0f, 1.5f, 9000.0f, 260.0f, 1150.0f, 1, 240.0f, 142.0f },

        { "HOUSE - Jackin Organ Bass", "HOUSE",
          860.0f, 20.0f, 52.0f, 190.0f, 28.0f, 14.0f, 42.0f, 30.0f, 68.0f, 14.0f, 8.0f, 0.8f,
          2, 0, 8.0f, 48.0f, 3.5f, 88.0f, 0.8f, 7000.0f, 2.0f, 120.0f, 0, 320.0f, 92.0f },

        { "HOUSE - Ibiza Sunset Pluck", "HOUSE",
          1400.0f, 24.0f, 60.0f, 290.0f, 46.0f, 44.0f, 22.0f, 28.0f, 20.0f, 54.0f, 46.0f, -0.4f,
          2, 1, 0.0f, 28.0f, 0.5f, 100.0f, 2.8f, 11000.0f, 3.0f, 320.0f, 2, 290.0f, 140.0f },

        // ==================== TECH HOUSE (16..23) ====================
        { "TECH HOUSE - Rolling Sub Bass", "TECH HOUSE",
          340.0f, 24.0f, 56.0f, 185.0f, 18.0f, 6.0f, 48.0f, 46.0f, 86.0f, 4.0f, 0.0f, 1.4f,
          1, 0, 16.0f, 58.0f, 4.5f, 68.0f, 0.5f, 5500.0f, 2.0f, 95.0f, 0, 400.0f, 72.0f },

        { "TECH HOUSE - Dirty Donk Bass", "TECH HOUSE",
          1850.0f, 32.0f, 68.0f, 175.0f, 54.0f, 18.0f, 64.0f, 36.0f, 64.0f, 12.0f, 6.0f, 0.6f,
          1, 0, 10.0f, 62.0f, 3.2f, 82.0f, 1.6f, 6800.0f, 1.5f, 110.0f, 0, 360.0f, 98.0f },

        { "TECH HOUSE - Minimal Perc Stab", "TECH HOUSE",
          1100.0f, 38.0f, 72.0f, 120.0f, 74.0f, 22.0f, 38.0f, 22.0f, 16.0f, 28.0f, 38.0f, 0.2f,
          1, 1, 0.0f, 54.0f, -1.5f, 140.0f, 2.4f, 8500.0f, 1.5f, 140.0f, 0, 420.0f, 126.0f },

        { "TECH HOUSE - Dark Warehouse Lead", "TECH HOUSE",
          2100.0f, 46.0f, 52.0f, 290.0f, 82.0f, 36.0f, 68.0f, 40.0f, 38.0f, 38.0f, 34.0f, -0.4f,
          1, 1, 24.0f, 48.0f, 1.8f, 90.0f, 2.2f, 8000.0f, 4.0f, 240.0f, 1, 340.0f, 134.0f },

        { "TECH HOUSE - Vocal-Style Chop", "TECH HOUSE",
          1650.0f, 52.0f, 44.0f, 220.0f, 66.0f, 30.0f, 46.0f, 34.0f, 18.0f, 34.0f, 40.0f, 0.0f,
          2, 1, 0.0f, 42.0f, 0.0f, 130.0f, 2.0f, 7200.0f, 8.0f, 180.0f, 0, 320.0f, 128.0f },

        { "TECH HOUSE - Peak-Time Siren", "TECH HOUSE",
          5400.0f, 58.0f, 64.0f, 420.0f, 88.0f, 42.0f, 54.0f, 52.0f, 26.0f, 48.0f, 48.0f, -1.0f,
          1, 1, 68.0f, 40.0f, 0.5f, 110.0f, 3.2f, 10000.0f, 10.0f, 340.0f, 2, 380.0f, 150.0f },

        { "TECH HOUSE - Rubber Groove Bass", "TECH HOUSE",
          620.0f, 42.0f, 74.0f, 160.0f, 32.0f, 10.0f, 52.0f, 54.0f, 82.0f, 6.0f, 4.0f, 1.0f,
          1, 0, 22.0f, 64.0f, 4.0f, 72.0f, 0.8f, 6200.0f, 1.5f, 92.0f, 0, 420.0f, 80.0f },

        { "TECH HOUSE - Afterhours Hypno", "TECH HOUSE",
          920.0f, 44.0f, 58.0f, 250.0f, 64.0f, 50.0f, 44.0f, 48.0f, 48.0f, 46.0f, 54.0f, -0.6f,
          1, 1, 12.0f, 36.0f, 2.5f, 85.0f, 1.2f, 7800.0f, 6.0f, 260.0f, 1, 300.0f, 144.0f }
    }};
}

const std::array<GridPulsePreset, PresetManager::kNumPresets>& PresetManager::getPresets() noexcept
{
    return kFactoryPresets;
}

const GridPulsePreset& PresetManager::getPreset (int index) noexcept
{
    const int clamped = juce::jlimit (0, kNumPresets - 1, index);
    return kFactoryPresets[static_cast<size_t> (clamped)];
}

void PresetManager::applyPreset (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& p = getPreset (index);

    auto setParam = [&apvts] (const char* id, float plainValue)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    };

    setParam (GridPulseParams::cutoff, p.cutoff);
    setParam (GridPulseParams::resonance, p.resonance);
    setParam (GridPulseParams::envAmt, p.envAmt);
    setParam (GridPulseParams::decay, p.decay);
    setParam (GridPulseParams::shape, p.shape);
    setParam (GridPulseParams::detune, p.detune);
    setParam (GridPulseParams::warmth, p.warmth);
    setParam (GridPulseParams::pump, p.pump);
    setParam (GridPulseParams::subLevel, p.subLevel);
    setParam (GridPulseParams::reverbMix, p.reverbMix);
    setParam (GridPulseParams::delayMix, p.delayMix);
    setParam (GridPulseParams::outputGain, p.outputGain);

    setParam (GridPulseParams::engineMode, static_cast<float> (p.engineMode));
    setParam (GridPulseParams::unisonMode, static_cast<float> (p.unisonMode));
    setParam (GridPulseParams::glide, p.glide);
    setParam (GridPulseParams::punch, p.punch);
    setParam (GridPulseParams::lowGain, p.lowGain);
    setParam (GridPulseParams::lowFreq, p.lowFreq);
    setParam (GridPulseParams::highGain, p.highGain);
    setParam (GridPulseParams::highFreq, p.highFreq);
    setParam (GridPulseParams::attack, p.attack);
    setParam (GridPulseParams::release, p.release);
    setParam (GridPulseParams::reverbMode, static_cast<float> (p.reverbMode));
    setParam (GridPulseParams::spaceLoCut, p.spaceLoCut);
    setParam (GridPulseParams::width, p.width);
}
