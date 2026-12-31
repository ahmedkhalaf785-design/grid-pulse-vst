#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <iostream>
#include <memory>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets/PresetManager.h"

static bool check (bool cond, const juce::String& msg)
{
    if (! cond)
    {
        std::cerr << "[FAIL] " << msg << std::endl;
        return false;
    }
    std::cout << "[PASS] " << msg << std::endl;
    return true;
}

static bool renderPresetAudio (GridPulseAudioProcessor& proc,
                               int presetIndex,
                               float& outRms,
                               float& outPeak,
                               bool& hasBadFloat)
{
    proc.loadFactoryPreset (presetIndex);
    proc.releaseResources();
    proc.prepareToPlay (44100.0, 512);

    const int totalBlocks = 18;
    juce::AudioBuffer<float> buf (2, 512);
    double sumSq = 0.0;
    long long count = 0;
    outPeak = 0.0f;
    hasBadFloat = false;

    for (int b = 0; b < totalBlocks; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0)
        {
            const int note = (presetIndex % 4 == 2) ? 38 : 57; // Bass note or chord root
            midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 112), 0);
            if (presetIndex % 4 != 2)
                midi.addEvent (juce::MidiMessage::noteOn (1, note + 7, (juce::uint8) 100), 4);
        }
        else if (b == 12)
        {
            const int note = (presetIndex % 4 == 2) ? 38 : 57;
            midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
            if (presetIndex % 4 != 2)
                midi.addEvent (juce::MidiMessage::noteOff (1, note + 7), 0);
        }

        proc.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* rd = buf.getReadPointer (ch);
            for (int i = 0; i < 512; ++i)
            {
                const float v = rd[i];
                if (! std::isfinite (v))
                    hasBadFloat = true;
                outPeak = std::max (outPeak, std::abs (v));
                sumSq += static_cast<double> (v) * static_cast<double> (v);
                ++count;
            }
        }
    }

    outRms = static_cast<float> (std::sqrt (sumSq / std::max (1LL, count)));
    return (! hasBadFloat && outRms > 0.005f && outPeak <= 1.05f);
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;

    juce::String renderPath;
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (juce::String (argv[i]) == "--render-ui")
            renderPath = argv[i + 1];
    }

    GridPulseAudioProcessor proc;
    bool allOk = true;

    // 1. Verify exact canonical parameter indices 0..11
    std::cout << "=== Verifying Parameter Indices 0..11 ===" << std::endl;
    const auto& params = proc.getParameters();
    allOk &= check (params.size() == GridPulseParams::kNumParameters,
                    "Total parameters == " + juce::String (GridPulseParams::kNumParameters)
                    + " (actual " + juce::String (params.size()) + ")");

    for (int i = 0; i < GridPulseParams::kNumMiniLabControls; ++i)
    {
        auto* pWithId = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[i]);
        const juce::String actualId = (pWithId != nullptr) ? pWithId->paramID : "";
        const juce::String expectedId = GridPulseParams::kAllParamIDs[static_cast<size_t> (i)];
        allOk &= check (actualId == expectedId,
                        "Param[" + juce::String (i) + "] == " + expectedId + " (actual " + actualId + ")");
    }

    // 2. Verify all 24 Trance / House / Tech House presets produce clean bounded audio
    std::cout << "\n=== Verifying All 24 Factory Presets ===" << std::endl;
    for (int i = 0; i < PresetManager::kNumPresets; ++i)
    {
        float rms = 0.0f, peak = 0.0f;
        bool bad = false;
        const bool ok = renderPresetAudio (proc, i, rms, peak, bad);
        const juce::String label = "Preset " + juce::String (i) + " (" + PresetManager::getPreset (i).name
                                 + ") RMS=" + juce::String (rms, 3) + " peak=" + juce::String (peak, 3);
        allOk &= check (ok, label);
    }

    // 3. Verify MiniLab 3 Arturia Mode & DAW Mode CC mappings
    std::cout << "\n=== Verifying MiniLab 3 MIDI CC Auto-Mapping ===" << std::endl;
    proc.prepareToPlay (44100.0, 256);
    {
        juce::AudioBuffer<float> buf (2, 256);
        // Arturia Mode Knob 1 (CC 74 -> cutoff index 0)
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 16), 0);
            proc.processBlock (buf, midi);
            const float norm = proc.getAPVTS().getParameter (GridPulseParams::cutoff)->getValue();
            allOk &= check (std::abs (norm - (16.0f / 127.0f)) < 0.02f,
                            "Arturia CC 74 -> Cutoff normalized=" + juce::String (norm, 3));
        }
        // DAW Mode Knob 1 (CC 86 -> cutoff index 0)
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 86, 110), 0);
            proc.processBlock (buf, midi);
            const float norm = proc.getAPVTS().getParameter (GridPulseParams::cutoff)->getValue();
            allOk &= check (std::abs (norm - (110.0f / 127.0f)) < 0.02f,
                            "DAW CC 86 -> Cutoff normalized=" + juce::String (norm, 3));
        }
        // DAW Mode Fader 1 (CC 14 -> subLevel index 8)
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 14, 95), 0);
            proc.processBlock (buf, midi);
            const float norm = proc.getAPVTS().getParameter (GridPulseParams::subLevel)->getValue();
            allOk &= check (std::abs (norm - (95.0f / 127.0f)) < 0.02f,
                            "DAW CC 14 -> Sub Level normalized=" + juce::String (norm, 3));
        }
        // Arturia Mode Fader 4 (CC 17 -> outputGain index 11)
        {
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 17, 64), 0);
            proc.processBlock (buf, midi);
            const float norm = proc.getAPVTS().getParameter (GridPulseParams::outputGain)->getValue();
            allOk &= check (std::abs (norm - (64.0f / 127.0f)) < 0.02f,
                            "Arturia CC 17 -> Output Gain normalized=" + juce::String (norm, 3));
        }
    }

    // 4. Verify MIDI Learn + XML state save/restore round-trip
    std::cout << "\n=== Verifying MIDI Learn & XML State Round-Trip ===" << std::endl;
    {
        auto& ml = proc.getMiniLabMapper();
        const int warmthIdx = GridPulseParams::indexOfParam (GridPulseParams::warmth);
        ml.startMidiLearn (warmthIdx);

        juce::AudioBuffer<float> buf (2, 128);
        juce::MidiBuffer midiLearn;
        midiLearn.addEvent (juce::MidiMessage::controllerEvent (1, 105, 80), 0);
        proc.processBlock (buf, midiLearn);
        allOk &= check (ml.getParamForCC (105) == warmthIdx,
                        "MIDI Learn mapped CC 105 -> Warmth (idx " + juce::String (warmthIdx) + ")");

        proc.loadFactoryPreset (9); // HOUSE · Deep Chord Stab
        juce::MemoryBlock state;
        proc.getStateInformation (state);

        GridPulseAudioProcessor restored;
        restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
        allOk &= check (restored.getCurrentProgram() == 9,
                        "Restored presetIndex == 9");
        allOk &= check (restored.getMiniLabMapper().getParamForCC (105) == warmthIdx,
                        "Restored custom MIDI Learn CC 105 -> Warmth");
    }

    // 5. Verify Bypass
    std::cout << "\n=== Verifying Bypass ===" << std::endl;
    {
        if (auto* bp = proc.getBypassParameter())
            bp->setValueNotifyingHost (1.0f);
        juce::AudioBuffer<float> buf (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 120), 0);
        proc.processBlock (buf, midi);
        float maxAbs = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                maxAbs = std::max (maxAbs, std::abs (buf.getSample (ch, i)));
        allOk &= check (maxAbs == 0.0f, "Bypass outputs silence");
        if (auto* bp = proc.getBypassParameter())
            bp->setValueNotifyingHost (0.0f);
    }

    // 6. Optional UI snapshot render
    if (renderPath.isNotEmpty())
    {
        std::cout << "\n=== Rendering UI Screenshot ===" << std::endl;
        GridPulseAudioProcessor uiProc;
        uiProc.loadFactoryPreset (0);
        uiProc.prepareToPlay (44100.0, 512);

        // Pump a lively chord so meters and LEDs show realistic active lighting in preview
        juce::AudioBuffer<float> buf (2, 512);
        for (int b = 0; b < 6; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 118), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 110), 2);
                midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 112), 4);
                midi.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 108), 6);
            }
            uiProc.processBlock (buf, midi);
        }

        std::unique_ptr<juce::AudioProcessorEditor> editor (uiProc.createEditor());
        editor->setSize (940, 640);
        editor->resized();

        // Trigger one timer refresh so meters light up in snapshot
        juce::MessageManager::getInstance()->runDispatchLoopUntil (80);

        auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        juce::File outFile (renderPath);
        outFile.getParentDirectory().createDirectory();
        if (outFile.existsAsFile())
            outFile.deleteFile();

        juce::FileOutputStream stream (outFile);
        juce::PNGImageFormat png;
        const bool wrote = stream.openedOk() && png.writeImageToStream (snapshot, stream);
        allOk &= check (wrote && outFile.getSize() > 10000,
                        "Rendered UI PNG to " + renderPath + " (" + juce::String (outFile.getSize()) + " bytes)");
    }

    std::cout << "\nRESULT: " << (allOk ? "ALL CHECKS PASSED" : "FAILED") << std::endl;
    return allOk ? 0 : 1;
}
