#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>

struct FxParams
{
    float punch = 0.25f;       // 0..1
    float pump = 0.25f;        // 0..1
    float lowGainDb = 0.0f;    // -12..+12 dB
    float lowFreqHz = 100.0f;  // 40..250 Hz
    float highGainDb = 0.0f;   // -12..+12 dB
    float highFreqHz = 10000.0f;
    float warmth = 0.22f;      // 0..1
    float reverbMix = 0.30f;   // 0..1
    int reverbMode = 1;        // 0: CLUB, 1: PLATE, 2: HALL
    float delayMix = 0.24f;    // 0..1
    float spaceLoCutHz = 280.0f;
    float width = 1.15f;       // 0..2.0
    float outputGainDb = 0.0f; // -18..+6 dB
};

class ClubFxRack
{
public:
    ClubFxRack() = default;

    void prepare (double newSampleRate, int maxBlockSize);
    void reset();

    void process (juce::AudioBuffer<float>& buffer,
                  const FxParams& params,
                  double bpm,
                  bool hostPlaying,
                  double ppqPosition);

    // Lock-free telemetry for UI meters & indicators
    float getPrePeakL() const noexcept { return prePeakL.load (std::memory_order_relaxed); }
    float getPrePeakR() const noexcept { return prePeakR.load (std::memory_order_relaxed); }
    float getPostPeakL() const noexcept { return postPeakL.load (std::memory_order_relaxed); }
    float getPostPeakR() const noexcept { return postPeakR.load (std::memory_order_relaxed); }
    float getPunchGrDb() const noexcept { return punchGrDb.load (std::memory_order_relaxed); }
    float getPumpGrDb() const noexcept { return pumpGrDb.load (std::memory_order_relaxed); }
    bool isLimiting() const noexcept { return limitingActive.load (std::memory_order_relaxed); }
    float getCurrentBpm() const noexcept { return currentBpm.load (std::memory_order_relaxed); }

private:
    void updateEqCoefficients (const FxParams& params);
    void updateSpaceFilters (const FxParams& params);

    double sampleRate = 44100.0;

    // Punch compressor state
    float compEnv = 0.0f;
    float prevSampleL = 0.0f;
    float prevSampleR = 0.0f;

    // Quarter-note club sidechain pump phase (fallback when transport stopped)
    double pumpPhase = 0.0;

    // Tone EQ filters
    juce::dsp::IIR::Filter<float> lowShelfL, lowShelfR;
    juce::dsp::IIR::Filter<float> highShelfL, highShelfR;
    float lastLowFreq = -1.0f, lastLowGain = -999.0f;
    float lastHighFreq = -1.0f, lastHighGain = -999.0f;

    // Stereo width mono-bass crossover (~140 Hz)
    juce::dsp::LinkwitzRileyFilter<float> bassSplitL, bassSplitR;

    // Ping-pong stereo delay buffers (pre-allocated in prepare)
    std::vector<float> delayBufL;
    std::vector<float> delayBufR;
    int delayWriteIdx = 0;
    int maxDelaySamples = 0;
    float smoothedDelaySamples = 16000.0f;

    // Reverb & space HPF
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams {};
    int lastReverbMode = -1;
    juce::dsp::StateVariableTPTFilter<float> spaceHpfL, spaceHpfR;
    juce::dsp::StateVariableTPTFilter<float> delayHpfL, delayHpfR;
    float lastSpaceLoCut = -1.0f;
    juce::AudioBuffer<float> reverbScratch;

    // Limiter state
    float limiterEnv = 1.0f;

    // Telemetry atomics
    std::atomic<float> prePeakL { 0.0f };
    std::atomic<float> prePeakR { 0.0f };
    std::atomic<float> postPeakL { 0.0f };
    std::atomic<float> postPeakR { 0.0f };
    std::atomic<float> punchGrDb { 0.0f };
    std::atomic<float> pumpGrDb { 0.0f };
    std::atomic<bool> limitingActive { false };
    std::atomic<float> currentBpm { 126.0f };
};
