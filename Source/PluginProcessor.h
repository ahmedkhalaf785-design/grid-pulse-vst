#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "DSP/ClubSynth.h"
#include "DSP/ClubFxRack.h"
#include "MIDI/MiniLabMapper.h"
#include "Presets/PresetManager.h"

class GridPulseAudioProcessor : public juce::AudioProcessor
{
public:
    GridPulseAudioProcessor();
    ~GridPulseAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return PresetManager::kNumPresets; }
    int getCurrentProgram() override { return currentPresetIndex.load (std::memory_order_relaxed); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }
    MiniLabMapper& getMiniLabMapper() noexcept { return miniLabMapper; }
    const MiniLabMapper& getMiniLabMapper() const noexcept { return miniLabMapper; }

    // Telemetry getters for UI
    float getPrePeakL() const noexcept { return fxRack.getPrePeakL(); }
    float getPrePeakR() const noexcept { return fxRack.getPrePeakR(); }
    float getPostPeakL() const noexcept { return fxRack.getPostPeakL(); }
    float getPostPeakR() const noexcept { return fxRack.getPostPeakR(); }
    float getPunchGrDb() const noexcept { return fxRack.getPunchGrDb(); }
    float getPumpGrDb() const noexcept { return fxRack.getPumpGrDb(); }
    bool isLimiting() const noexcept { return fxRack.isLimiting(); }
    int getActiveVoices() const noexcept { return synth.getActiveVoiceCount(); }
    float getCurrentBpm() const noexcept { return fxRack.getCurrentBpm(); }

    void loadFactoryPreset (int index);

private:
    SynthParams readSynthParams() const noexcept;
    FxParams readFxParams() const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    MiniLabMapper miniLabMapper;
    ClubSynth synth;
    ClubFxRack fxRack;

    // Raw cached atomic pointers for zero-overhead real-time reads
    std::atomic<float>* pCutoff = nullptr;
    std::atomic<float>* pResonance = nullptr;
    std::atomic<float>* pEnvAmt = nullptr;
    std::atomic<float>* pDecay = nullptr;
    std::atomic<float>* pShape = nullptr;
    std::atomic<float>* pDetune = nullptr;
    std::atomic<float>* pWarmth = nullptr;
    std::atomic<float>* pPump = nullptr;
    std::atomic<float>* pSubLevel = nullptr;
    std::atomic<float>* pReverbMix = nullptr;
    std::atomic<float>* pDelayMix = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pEngineMode = nullptr;
    std::atomic<float>* pUnisonMode = nullptr;
    std::atomic<float>* pGlide = nullptr;
    std::atomic<float>* pPunch = nullptr;
    std::atomic<float>* pLowGain = nullptr;
    std::atomic<float>* pLowFreq = nullptr;
    std::atomic<float>* pHighGain = nullptr;
    std::atomic<float>* pHighFreq = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pReverbMode = nullptr;
    std::atomic<float>* pSpaceLoCut = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pBypass = nullptr;

    juce::RangedAudioParameter* bypassParam = nullptr;
    std::atomic<int> currentPresetIndex { 0 };
    double fallbackBpm = 126.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GridPulseAudioProcessor)
};
