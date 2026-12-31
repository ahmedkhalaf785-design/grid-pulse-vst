#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

struct SynthParams
{
    int engineMode = 0;      // 0: SAW, 1: FM, 2: ORG
    int unisonMode = 1;      // 0: 1V, 1: 7V
    float shape = 0.35f;     // 0..1
    float detune = 0.45f;    // 0..1
    float subLevel = 0.35f;  // 0..1
    float glideMs = 0.0f;    // 0..250 ms
    float cutoffHz = 12000.0f;
    float resonance = 0.18f; // 0..0.95
    float envAmt = 0.45f;    // -1..1
    float attackMs = 4.0f;
    float decayMs = 320.0f;
    float releaseMs = 260.0f;
};

class ClubSynth
{
public:
    static constexpr int kNumVoices = 12;
    static constexpr int kMaxUnison = 7;

    ClubSynth() = default;

    void prepare (double newSampleRate, int maxBlockSize);
    void reset();

    void handleNoteOn (int midiNote, float velocity, bool monoLegato);
    void handleNoteOff (int midiNote);
    void handleAllNotesOff();
    void setPitchBend (int pitchWheelValue); // 0..16383
    void setModWheel (int ccValue);          // 0..127

    void render (juce::AudioBuffer<float>& outputBuffer,
                 int startSample,
                 int numSamples,
                 const SynthParams& params);

    int getActiveVoiceCount() const noexcept { return activeVoiceCount.load (std::memory_order_relaxed); }

private:
    struct Voice
    {
        bool active = false;
        bool sustained = false;
        bool releasing = false;
        int midiNote = -1;
        float velocity = 0.0f;
        uint64_t age = 0;

        float currentFreq = 440.0f;
        float targetFreq = 440.0f;

        std::array<float, kMaxUnison> phases {};
        std::array<float, kMaxUnison> modPhases {};
        float subPhase = 0.0f;
        float vibratoPhase = 0.0f;
        float clickEnv = 0.0f;

        // Amp ADSR state
        enum class EnvStage { idle, attack, decay, sustain, release };
        EnvStage ampStage = EnvStage::idle;
        float ampEnv = 0.0f;

        // Filter / FM decay envelope
        float filtEnv = 0.0f;

        // 24 dB/oct ladder-style cascaded TPT filters (L and R)
        juce::dsp::StateVariableTPTFilter<float> flt1L, flt1R;
        juce::dsp::StateVariableTPTFilter<float> flt2L, flt2R;
    };

    int allocateVoice (int midiNote, bool monoLegato);
    static float polyBlep (float t, float dt) noexcept;
    void resetVoiceFilters (Voice& v) noexcept;

    double sampleRate = 44100.0;
    uint64_t voiceAgeCounter = 0;
    float pitchBendSemitones = 0.0f;
    float modWheel = 0.0f;

    std::array<Voice, kNumVoices> voices;
    std::array<int, 8> heldNotes {};
    int numHeldNotes = 0;

    std::atomic<int> activeVoiceCount { 0 };
};
