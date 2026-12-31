#include "ClubSynth.h"

namespace
{
    constexpr std::array<float, ClubSynth::kMaxUnison> kDetuneOffsets = {
        -0.110f, -0.062f, -0.0195f, 0.0f, 0.0199f, 0.0628f, 0.107f
    };

    constexpr std::array<float, ClubSynth::kMaxUnison> kStereoPans = {
        -0.88f, -0.58f, -0.28f, 0.0f, 0.28f, 0.58f, 0.88f
    };

    constexpr std::array<float, ClubSynth::kMaxUnison> kPhaseSeeds = {
        0.07f, 0.23f, 0.41f, 0.0f, 0.63f, 0.79f, 0.91f
    };

    inline float midiToFreq (float note) noexcept
    {
        return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
    }
}

void ClubSynth::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 44100.0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (std::max (1, maxBlockSize));
    spec.numChannels = 1;

    for (auto& v : voices)
    {
        v.flt1L.prepare (spec);
        v.flt1R.prepare (spec);
        v.flt2L.prepare (spec);
        v.flt2R.prepare (spec);
        v.flt1L.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.flt1R.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.flt2L.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.flt2R.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    reset();
}

void ClubSynth::reset()
{
    for (auto& v : voices)
    {
        v.active = false;
        v.sustained = false;
        v.releasing = false;
        v.midiNote = -1;
        v.velocity = 0.0f;
        v.ampStage = Voice::EnvStage::idle;
        v.ampEnv = 0.0f;
        v.filtEnv = 0.0f;
        v.clickEnv = 0.0f;
        v.subPhase = 0.0f;
        v.vibratoPhase = 0.0f;
        v.phases.fill (0.0f);
        v.modPhases.fill (0.0f);
        resetVoiceFilters (v);
    }

    numHeldNotes = 0;
    heldNotes.fill (-1);
    pitchBendSemitones = 0.0f;
    modWheel = 0.0f;
    activeVoiceCount.store (0, std::memory_order_relaxed);
}

void ClubSynth::resetVoiceFilters (Voice& v) noexcept
{
    v.flt1L.reset();
    v.flt1R.reset();
    v.flt2L.reset();
    v.flt2R.reset();
}

float ClubSynth::polyBlep (float t, float dt) noexcept
{
    if (dt <= 0.0f)
        return 0.0f;

    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

int ClubSynth::allocateVoice (int midiNote, bool monoLegato)
{
    if (monoLegato)
        return 0;

    // Retrigger same note if already active
    for (int i = 0; i < kNumVoices; ++i)
        if (voices[static_cast<size_t> (i)].active && voices[static_cast<size_t> (i)].midiNote == midiNote)
            return i;

    // Find an idle voice
    for (int i = 0; i < kNumVoices; ++i)
        if (! voices[static_cast<size_t> (i)].active)
            return i;

    // Prefer stealing the quietest releasing voice
    int bestIndex = 0;
    float lowestEnv = 999.0f;
    bool foundReleasing = false;

    for (int i = 0; i < kNumVoices; ++i)
    {
        const auto& v = voices[static_cast<size_t> (i)];
        if (v.ampStage == Voice::EnvStage::release)
        {
            if (! foundReleasing || v.ampEnv < lowestEnv)
            {
                foundReleasing = true;
                lowestEnv = v.ampEnv;
                bestIndex = i;
            }
        }
        else if (! foundReleasing && v.age < voices[static_cast<size_t> (bestIndex)].age)
        {
            bestIndex = i;
        }
    }
    return bestIndex;
}

void ClubSynth::handleNoteOn (int midiNote, float velocity, bool monoLegato)
{
    if (velocity <= 0.0001f)
    {
        handleNoteOff (midiNote);
        return;
    }

    const float noteFreq = midiToFreq (static_cast<float> (midiNote));

    if (monoLegato)
    {
        bool alreadyHeld = false;
        for (int i = 0; i < numHeldNotes; ++i)
            if (heldNotes[static_cast<size_t> (i)] == midiNote)
                alreadyHeld = true;

        if (! alreadyHeld && numHeldNotes < static_cast<int> (heldNotes.size()))
            heldNotes[static_cast<size_t> (numHeldNotes++)] = midiNote;

        auto& v = voices[0];
        const bool legatoGlide = v.active && ! v.releasing;

        v.midiNote = midiNote;
        v.targetFreq = noteFreq;
        v.velocity = juce::jlimit (0.15f, 1.0f, velocity);
        v.age = ++voiceAgeCounter;

        if (! legatoGlide)
        {
            v.currentFreq = noteFreq;
            v.active = true;
            v.sustained = true;
            v.releasing = false;
            v.ampStage = Voice::EnvStage::attack;
            v.filtEnv = 1.0f;
            v.clickEnv = 1.0f;
            v.subPhase = 0.0f;
            for (int u = 0; u < kMaxUnison; ++u)
            {
                v.phases[static_cast<size_t> (u)] = kPhaseSeeds[static_cast<size_t> (u)];
                v.modPhases[static_cast<size_t> (u)] = 0.0f;
            }
            resetVoiceFilters (v);
        }
        else
        {
            // Smooth legato pitch slide with subtle filter re-accent
            v.filtEnv = std::max (v.filtEnv, 0.72f);
            v.ampStage = Voice::EnvStage::decay;
        }
        return;
    }

    const int idx = allocateVoice (midiNote, false);
    auto& v = voices[static_cast<size_t> (idx)];
    const bool stealing = v.active;

    v.active = true;
    v.sustained = true;
    v.releasing = false;
    v.midiNote = midiNote;
    v.velocity = juce::jlimit (0.12f, 1.0f, velocity);
    v.targetFreq = noteFreq;
    v.currentFreq = noteFreq;
    v.age = ++voiceAgeCounter;
    v.ampStage = Voice::EnvStage::attack;
    v.filtEnv = 1.0f;
    v.clickEnv = 1.0f;

    if (! stealing)
    {
        v.ampEnv = 0.0f;
        v.subPhase = 0.0f;
        v.vibratoPhase = static_cast<float> (idx) * 0.13f;
        for (int u = 0; u < kMaxUnison; ++u)
        {
            v.phases[static_cast<size_t> (u)] = kPhaseSeeds[static_cast<size_t> (u)];
            v.modPhases[static_cast<size_t> (u)] = 0.0f;
        }
        resetVoiceFilters (v);
    }
    else
    {
        // Keep ampEnv low-floor to avoid clicks while re-triggering cleanly
        v.ampEnv = std::min (v.ampEnv, 0.15f);
    }
}

void ClubSynth::handleNoteOff (int midiNote)
{
    // Update mono held-note stack
    for (int i = 0; i < numHeldNotes; ++i)
    {
        if (heldNotes[static_cast<size_t> (i)] == midiNote)
        {
            for (int j = i; j < numHeldNotes - 1; ++j)
                heldNotes[static_cast<size_t> (j)] = heldNotes[static_cast<size_t> (j + 1)];
            --numHeldNotes;
            break;
        }
    }

    for (auto& v : voices)
    {
        if (v.active && v.midiNote == midiNote && ! v.releasing)
        {
            if (numHeldNotes > 0 && &v == &voices[0] && v.sustained)
            {
                // Return to previous held note in mono-legato stack
                const int prevNote = heldNotes[static_cast<size_t> (numHeldNotes - 1)];
                v.midiNote = prevNote;
                v.targetFreq = midiToFreq (static_cast<float> (prevNote));
            }
            else
            {
                v.sustained = false;
                v.releasing = true;
                v.ampStage = Voice::EnvStage::release;
            }
        }
    }
}

void ClubSynth::handleAllNotesOff()
{
    numHeldNotes = 0;
    for (auto& v : voices)
    {
        if (v.active)
        {
            v.sustained = false;
            v.releasing = true;
            v.ampStage = Voice::EnvStage::release;
        }
    }
}

void ClubSynth::setPitchBend (int pitchWheelValue)
{
    const float norm = (static_cast<float> (pitchWheelValue) - 8192.0f) / 8192.0f;
    pitchBendSemitones = juce::jlimit (-1.0f, 1.0f, norm) * 2.0f;
}

void ClubSynth::setModWheel (int ccValue)
{
    modWheel = juce::jlimit (0.0f, 1.0f, static_cast<float> (ccValue) / 127.0f);
}

void ClubSynth::render (juce::AudioBuffer<float>& outputBuffer,
                        int startSample,
                        int numSamples,
                        const SynthParams& params)
{
    if (numSamples <= 0)
        return;

    const float sr = static_cast<float> (sampleRate);
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float nyquistLimit = sr * 0.44f;

    const bool isUnison7 = (params.unisonMode == 1);
    const int numUnison = isUnison7 ? kMaxUnison : 1;
    const float unisonNorm = isUnison7 ? 0.34f : 0.85f;
    const float detuneSpread = params.detune * 0.65f; // up to ~0.7 semitones max outer voice
    const float pitchBendMul = std::pow (2.0f, pitchBendSemitones / 12.0f);

    // Precompute envelope coefficients per block
    const float atkSec = std::max (0.001f, params.attackMs * 0.001f);
    const float decSec = std::max (0.012f, params.decayMs * 0.001f);
    const float relSec = std::max (0.008f, params.releaseMs * 0.001f);
    const float atkRate = 1.0f / (atkSec * sr);
    const float decCoeff = std::exp (-3.8f / (decSec * sr));
    const float relCoeff = std::exp (-4.6f / (relSec * sr));
    const float filtDecCoeff = std::exp (-4.2f / (decSec * sr));
    const float clickDecCoeff = std::exp (-1.0f / (0.0055f * sr));

    // Exponential glide coefficient
    const float glideCoeff = (params.glideMs > 0.5f)
        ? (1.0f - std::exp (-1.0f / (params.glideMs * 0.001f * sr)))
        : 1.0f;

    // Filter resonance mapping
    const float svfQ = 0.707f + params.resonance * 6.8f;

    // Slightly shape sustain depending on decay length so plucks feel snappy and pads hold full
    const float sustainLevel = (params.engineMode == 2)
        ? 0.58f
        : juce::jmap (juce::jlimit (0.0f, 1.0f, (params.decayMs - 120.0f) / 700.0f), 0.25f, 0.72f);

    // FM harmonic ratio selector based on shape
    const float fmRatio = (params.shape < 0.34f) ? 1.0f
                        : (params.shape < 0.68f) ? 2.0f
                                                 : 3.0f;

    float* outL = outputBuffer.getWritePointer (0, startSample);
    float* outR = outputBuffer.getWritePointer (1, startSample);

    int activeCount = 0;

    for (auto& v : voices)
    {
        if (! v.active)
            continue;

        for (int s = 0; s < numSamples; ++s)
        {
            // Amp envelope
            switch (v.ampStage)
            {
                case Voice::EnvStage::attack:
                    v.ampEnv += atkRate;
                    if (v.ampEnv >= 1.0f)
                    {
                        v.ampEnv = 1.0f;
                        v.ampStage = Voice::EnvStage::decay;
                    }
                    break;
                case Voice::EnvStage::decay:
                    v.ampEnv = sustainLevel + (v.ampEnv - sustainLevel) * decCoeff;
                    if (v.ampEnv <= sustainLevel + 0.0015f)
                    {
                        v.ampEnv = sustainLevel;
                        v.ampStage = Voice::EnvStage::sustain;
                    }
                    break;
                case Voice::EnvStage::sustain:
                    v.ampEnv = sustainLevel;
                    break;
                case Voice::EnvStage::release:
                    v.ampEnv *= relCoeff;
                    if (v.ampEnv < 0.0005f)
                    {
                        v.ampEnv = 0.0f;
                        v.active = false;
                        v.ampStage = Voice::EnvStage::idle;
                    }
                    break;
                case Voice::EnvStage::idle:
                    v.active = false;
                    break;
            }

            if (! v.active)
                break;

            // Filter / FM decay envelope & key click
            v.filtEnv *= filtDecCoeff;
            v.clickEnv *= clickDecCoeff;

            // Pitch glide & subtle vibrato from mod wheel
            v.currentFreq += (v.targetFreq - v.currentFreq) * glideCoeff;
            v.vibratoPhase += 5.4f / sr;
            if (v.vibratoPhase >= 1.0f)
                v.vibratoPhase -= 1.0f;
            const float vibratoMul = 1.0f + modWheel * 0.0085f * std::sin (v.vibratoPhase * twoPi);
            const float baseFreq = v.currentFreq * pitchBendMul * vibratoMul;

            float mixL = 0.0f;
            float mixR = 0.0f;

            if (params.engineMode == 0)
            {
                // SAW: JP-8000 style PolyBLEP Supersaw blended with variable-width Pulse
                const float pulseWidth = juce::jlimit (0.14f, 0.52f, 0.50f - params.shape * 0.34f);
                const float pulseMix = params.shape * 0.55f;
                const float sawMix = 1.0f - pulseMix * 0.45f;

                for (int u = 0; u < numUnison; ++u)
                {
                    const int slot = isUnison7 ? u : 3;
                    const float semiOffset = kDetuneOffsets[static_cast<size_t> (slot)] * detuneSpread * 12.0f;
                    const float uFreq = baseFreq * (isUnison7 ? std::pow (2.0f, semiOffset / 12.0f) : 1.0f);
                    const float dt = juce::jlimit (1e-6f, 0.45f, uFreq / sr);

                    float p = v.phases[static_cast<size_t> (u)];
                    float saw = 2.0f * p - 1.0f - polyBlep (p, dt);

                    float pw = (p < pulseWidth) ? 1.0f : -1.0f;
                    pw += polyBlep (p, dt);
                    float pShifted = p - pulseWidth;
                    if (pShifted < 0.0f)
                        pShifted += 1.0f;
                    pw -= polyBlep (pShifted, dt);

                    const float sig = saw * sawMix + pw * pulseMix;

                    const float pan = isUnison7 ? kStereoPans[static_cast<size_t> (slot)] * (0.35f + params.detune * 0.65f) : 0.0f;
                    const float gainL = 0.707f * (1.0f - pan * 0.55f);
                    const float gainR = 0.707f * (1.0f + pan * 0.55f);

                    mixL += sig * gainL;
                    mixR += sig * gainR;

                    p += dt;
                    if (p >= 1.0f)
                        p -= 1.0f;
                    v.phases[static_cast<size_t> (u)] = p;
                }
            }
            else if (params.engineMode == 1)
            {
                // FM: 2-Operator Stereo Phase Modulation (Tech House rolling bass, donks & metallic stabs)
                const float fmIndex = (0.35f + params.shape * 3.4f) * (0.28f + 0.72f * v.filtEnv) * (0.5f + 0.5f * v.velocity);
                const float fineDetuneScale = 0.014f * (0.2f + params.detune);

                for (int u = 0; u < numUnison; ++u)
                {
                    const int slot = isUnison7 ? u : 3;
                    const float ratioMul = isUnison7 ? (1.0f + kDetuneOffsets[static_cast<size_t> (slot)] * fineDetuneScale * 8.0f) : 1.0f;
                    const float uFreq = baseFreq * ratioMul;
                    const float dt = juce::jlimit (1e-6f, 0.45f, uFreq / sr);
                    const float modDt = juce::jlimit (1e-6f, 0.45f, (uFreq * fmRatio) / sr);

                    float p = v.phases[static_cast<size_t> (u)];
                    float mp = v.modPhases[static_cast<size_t> (u)];

                    const float mod = std::sin (mp * twoPi) * fmIndex;
                    const float car = std::sin (p * twoPi + mod);

                    const float pan = isUnison7 ? kStereoPans[static_cast<size_t> (slot)] * (0.3f + params.detune * 0.7f) : 0.0f;
                    mixL += car * 0.75f * (1.0f - pan * 0.55f);
                    mixR += car * 0.75f * (1.0f + pan * 0.55f);

                    p += dt;
                    if (p >= 1.0f)
                        p -= 1.0f;
                    mp += modDt;
                    if (mp >= 1.0f)
                        mp -= 1.0f;

                    v.phases[static_cast<size_t> (u)] = p;
                    v.modPhases[static_cast<size_t> (u)] = mp;
                }
            }
            else
            {
                // ORG: Classic House M1-style Additive Drawbar Organ & Deep Chord Stab
                const float brighten = params.shape;
                const int activeUnison = isUnison7 ? 3 : 1; // Rich warm stereo shimmer without phase wash

                for (int u = 0; u < activeUnison; ++u)
                {
                    const int slot = isUnison7 ? (u == 0 ? 1 : (u == 1 ? 3 : 5)) : 3;
                    const float semiOffset = isUnison7 ? kDetuneOffsets[static_cast<size_t> (slot)] * detuneSpread * 4.2f : 0.0f;
                    const float uFreq = baseFreq * std::pow (2.0f, semiOffset / 12.0f);
                    const float dt = juce::jlimit (1e-6f, 0.45f, uFreq / sr);

                    float p = v.phases[static_cast<size_t> (u)];
                    const float ang = p * twoPi;

                    float org = 0.52f * std::sin (ang)
                              + (0.32f + 0.16f * brighten) * std::sin (ang * 2.0f)
                              + (0.20f + 0.24f * brighten) * std::sin (ang * 3.0f)
                              + (0.10f + 0.20f * brighten) * std::sin (ang * 4.0f)
                              + (0.04f + 0.18f * brighten) * std::sin (ang * 6.0f);

                    // Subtle percussive organ key click on attack
                    org += v.clickEnv * 0.18f * std::sin (ang * 9.0f);
                    org *= 0.68f;

                    const float pan = isUnison7 ? kStereoPans[static_cast<size_t> (slot)] * 0.68f : 0.0f;
                    const float uScale = isUnison7 ? 0.58f : 1.0f;
                    mixL += org * uScale * (1.0f - pan * 0.5f);
                    mixR += org * uScale * (1.0f + pan * 0.5f);

                    p += dt;
                    if (p >= 1.0f)
                        p -= 1.0f;
                    v.phases[static_cast<size_t> (u)] = p;
                }
            }

            mixL *= unisonNorm;
            mixR *= unisonNorm;

            // Phase-locked -1 octave sub oscillator (pure sine + subtle triangle warmth)
            if (params.subLevel > 0.001f)
            {
                const float subFreq = baseFreq * 0.5f;
                const float subDt = juce::jlimit (1e-6f, 0.45f, subFreq / sr);
                const float tri = 2.0f * std::abs (2.0f * v.subPhase - 1.0f) - 1.0f;
                const float sine = std::sin (v.subPhase * twoPi);
                const float subSig = (0.78f * sine + 0.22f * tri) * params.subLevel * 0.72f;

                mixL += subSig;
                mixR += subSig;

                v.subPhase += subDt;
                if (v.subPhase >= 1.0f)
                    v.subPhase -= 1.0f;
            }

            // Compute modulated 24 dB/oct ladder filter cutoff
            const float envOctaves = params.envAmt * 5.2f * v.filtEnv;
            const float modOctaves = modWheel * 2.2f;
            const float velOctaves = (v.velocity - 0.5f) * 1.1f;
            const float finalCutoff = juce::jlimit (28.0f, nyquistLimit,
                params.cutoffHz * std::pow (2.0f, envOctaves + modOctaves + velOctaves));

            // Update cascaded SVF stages (throttle every 4 samples for CPU efficiency while staying smooth)
            if ((s & 3) == 0)
            {
                v.flt1L.setCutoffFrequency (finalCutoff);
                v.flt1R.setCutoffFrequency (finalCutoff);
                v.flt2L.setCutoffFrequency (finalCutoff);
                v.flt2R.setCutoffFrequency (finalCutoff);
                v.flt1L.setResonance (svfQ);
                v.flt1R.setResonance (svfQ);
                v.flt2L.setResonance (0.707f + params.resonance * 2.4f);
                v.flt2R.setResonance (0.707f + params.resonance * 2.4f);
            }

            // Stage 1 -> soft interstage analog saturation -> Stage 2
            float outSampleL = v.flt1L.processSample (0, mixL);
            float outSampleR = v.flt1R.processSample (0, mixR);
            const float satDrive = 1.0f + params.resonance * 0.85f;
            outSampleL = std::tanh (outSampleL * satDrive);
            outSampleR = std::tanh (outSampleR * satDrive);
            outSampleL = v.flt2L.processSample (0, outSampleL);
            outSampleR = v.flt2R.processSample (0, outSampleR);

            // Apply amp envelope + velocity scaling
            const float voiceGain = v.ampEnv * (0.35f + 0.65f * v.velocity) * 0.62f;
            outL[s] += outSampleL * voiceGain;
            outR[s] += outSampleR * voiceGain;
        }

        if (v.active)
            ++activeCount;
    }

    activeVoiceCount.store (activeCount, std::memory_order_relaxed);
}
