#pragma once

#include "DrumSynth.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace sf
{
// Synth engine types
enum class SynthVoiceType
{
    SuperSaw = 0, // JP-8000 7-voice detuned saw/pulse (Trance / Melodic House)
    MoogBass = 1, // Warm analog sub+saw+ladder LP (Lane 8 / Ben Bohmer)
    FmBass   = 2, // 2-op phase mod knock / rolling bass (Tech House / Techno)
    M1Organ  = 3, // Classic additive drawbar organ / deep chord stab (House)
    Acid303  = 4, // Squelchy resonant diode-ladder saw (Techno / Trance)
    Reese    = 5, // Dark detuned dual-saw sub swell (Melodic Techno)
    FmBell   = 6, // Glossy pluck / FM bell (Trance / House)
    VocalFrm = 7  // Dual bandpass vocal-formant EarCandy chop
};

struct NoteRenderCfg
{
    SynthVoiceType type = SynthVoiceType::SuperSaw;
    float cutoffHz = 1800.0f;
    float res01 = 0.22f;
    float envAmtOct = 3.2f;
    float detune01 = 0.55f;
    float subAmt = 0.35f;
    float attackSec = 0.004f;
    float decaySec = 0.26f;
    float releaseSec = 0.14f;
    float sustain = 0.45f;
    float drive = 0.25f;
    float fmRatio = 2.0f;
    float fmIndex = 2.2f;
    float pw = 0.5f;
};

// Render one polyphonic voice (or single note) into buffer at startSample
inline void renderSynthNote (StereoBuffer& buf, size_t startSample, float durSec,
                             float freqHz, float vel, const NoteRenderCfg& cfg, Rng& rng)
{
    const size_t noteSamps = static_cast<size_t> (std::max (0.015f, durSec) * kSampleRateF);
    const size_t relSamps = static_cast<size_t> (std::max (0.012f, cfg.releaseSec) * kSampleRateF);
    const size_t total = noteSamps + relSamps;

    std::array<float, 7> ph {};
    for (int u = 0; u < 7; ++u) ph[u] = rng.uniform() * 0.2f;
    float modPh = 0.0f, subPh = 0.0f;

    Ladder24 fltL, fltR;
    SvFilter form1, form2;
    const float nyq = kSampleRateF * 0.41f;
    const float atk = std::max (0.001f, cfg.attackSec);
    const float dec = std::max (0.015f, cfg.decaySec);
    const float rel = std::max (0.012f, cfg.releaseSec);

    const bool isMulti = (cfg.type == SynthVoiceType::SuperSaw || cfg.type == SynthVoiceType::Reese);
    const int nUni = (cfg.type == SynthVoiceType::SuperSaw) ? 7 : ((cfg.type == SynthVoiceType::Reese) ? 3 : 1);
    const float uniScale = (nUni == 7) ? 0.34f : ((nUni == 3) ? 0.55f : 0.90f);

    for (size_t i = 0; i < total && (startSample + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        float amp = 1.0f;
        if (i < noteSamps)
        {
            if (t < atk)
                amp = t / atk;
            else
                amp = cfg.sustain + (1.0f - cfg.sustain) * std::exp (-(t - atk) / dec);
        }
        else
        {
            const float tr = static_cast<float> (i - noteSamps) / kSampleRateF;
            const float endLevel = (durSec < atk) ? (durSec / atk)
                : (cfg.sustain + (1.0f - cfg.sustain) * std::exp (-(durSec - atk) / dec));
            amp = endLevel * std::exp (-tr * 4.5f / rel);
        }
        const float fEnv = std::exp (-t / (dec * 0.95f));
        float L = 0.0f, R = 0.0f;

        if (cfg.type == SynthVoiceType::SuperSaw || cfg.type == SynthVoiceType::Reese)
        {
            for (int u = 0; u < nUni; ++u)
            {
                const int slot = (nUni == 7) ? u : (u == 0 ? 1 : (u == 1 ? 3 : 5));
                const float semi = kSuperSawDetune[slot] * cfg.detune01 * (cfg.type == SynthVoiceType::Reese ? 6.5f : 8.2f);
                const float uf = freqHz * std::pow (2.0f, semi / 12.0f);
                const float dt = clampf (uf / kSampleRateF, 1e-6f, 0.42f);
                const float s = blepSaw (ph[u], dt) * 0.72f + blepPulse (ph[u], dt, cfg.pw) * 0.28f;
                const float pan = kSuperSawPan[slot] * (0.4f + cfg.detune01 * 0.6f);
                L += s * 0.707f * (1.0f - pan * 0.55f);
                R += s * 0.707f * (1.0f + pan * 0.55f);
                ph[u] += dt; if (ph[u] >= 1.0f) ph[u] -= 1.0f;
            }
            L *= uniScale; R *= uniScale;
        }
        else if (cfg.type == SynthVoiceType::MoogBass || cfg.type == SynthVoiceType::Acid303)
        {
            const float dt = clampf (freqHz / kSampleRateF, 1e-6f, 0.42f);
            float s = blepSaw (ph[0], dt);
            if (cfg.type == SynthVoiceType::MoogBass)
                s = s * 0.68f + blepPulse (ph[0], dt, 0.42f) * 0.32f;
            L = R = s * 0.85f;
            ph[0] += dt; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        }
        else if (cfg.type == SynthVoiceType::FmBass || cfg.type == SynthVoiceType::FmBell)
        {
            const float dt = clampf (freqHz / kSampleRateF, 1e-6f, 0.42f);
            const float mdt = clampf ((freqHz * cfg.fmRatio) / kSampleRateF, 1e-6f, 0.42f);
            const float idx = cfg.fmIndex * (cfg.type == SynthVoiceType::FmBell ? fEnv : (0.35f + 0.65f * fEnv));
            const float s = std::sin (ph[0] * kTwoPi + std::sin (modPh * kTwoPi) * idx) * 0.88f;
            L = R = s;
            ph[0] += dt; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
            modPh += mdt; if (modPh >= 1.0f) modPh -= 1.0f;
        }
        else if (cfg.type == SynthVoiceType::M1Organ)
        {
            const float dt = clampf (freqHz / kSampleRateF, 1e-6f, 0.42f);
            const float ang = ph[0] * kTwoPi;
            float s = 0.50f * std::sin (ang) + 0.34f * std::sin (ang * 2.0f)
                    + 0.24f * std::sin (ang * 3.0f) + 0.14f * std::sin (ang * 4.0f)
                    + 0.10f * std::sin (ang * 6.0f)
                    + 0.18f * std::exp (-t / 0.006f) * std::sin (ang * 9.0f);
            s *= 0.66f;
            L = s; R = s * 0.96f;
            ph[0] += dt; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        }
        else // VocalFrm EarCandy
        {
            const float dt = clampf (freqHz / kSampleRateF, 1e-6f, 0.42f);
            const float raw = blepSaw (ph[0], dt) * 0.8f + rng.whiteNoise() * 0.08f;
            const float f1 = 620.0f + 580.0f * fEnv;
            const float f2 = 1480.0f + 920.0f * fEnv;
            const float s = form1.process (raw, f1, 0.65f, 2) + form2.process (raw, f2, 0.62f, 2) * 0.7f;
            L = s * 0.82f; R = s * 0.78f;
            ph[0] += dt; if (ph[0] >= 1.0f) ph[0] -= 1.0f;
        }

        if (cfg.subAmt > 0.01f && ! isMulti)
        {
            const float subDt = clampf ((freqHz * 0.5f) / kSampleRateF, 1e-6f, 0.42f);
            const float sub = std::sin (subPh * kTwoPi) * cfg.subAmt * 0.75f;
            L += sub; R += sub;
            subPh += subDt; if (subPh >= 1.0f) subPh -= 1.0f;
        }
        else if (cfg.subAmt > 0.01f)
        {
            const float subDt = clampf ((freqHz * 0.5f) / kSampleRateF, 1e-6f, 0.42f);
            const float sub = std::sin (subPh * kTwoPi) * cfg.subAmt * 0.45f;
            L += sub; R += sub;
            subPh += subDt; if (subPh >= 1.0f) subPh -= 1.0f;
        }

        const float fc = clampf (cfg.cutoffHz * std::pow (2.0f, cfg.envAmtOct * fEnv), 45.0f, nyq);
        const float drv = 1.0f + cfg.drive * 2.1f;
        L = fltL.process (L, fc, cfg.res01, drv);
        R = fltR.process (R, fc, cfg.res01, drv);

        DrumAdd::addSample (buf, startSample + i, L * amp * vel * 0.65f, R * amp * vel * 0.65f);
    }
}

// Render 2-bar seamless melodic/bass/chord/arp/lead loop (2-pass wrap-around + baked club FX!)
// subType: 0=Bass, 1=Chord, 2=Arp/Acid, 3=Lead
inline StereoBuffer renderMelodicLoop (Genre genre, int subType, Rng& rng, double bpm, int keyIdx)
{
    const auto& key = kClubKeys[static_cast<size_t> (keyIdx % kClubKeys.size())];
    const int bars = 2;
    const size_t cycleLen = static_cast<size_t> (std::llround (bars * 4.0 * 60.0 / bpm * kSampleRate));
    StereoBuffer full (cycleLen * 2);
    const double stepSec = (60.0 / bpm) * 0.25;
    const int stepsPerCycle = bars * 16;

    NoteRenderCfg cfg;
    float pumpAmt = 0.35f, dlyMix = 0.0f, revMix = 0.0f;
    bool dlyDotted = true;

    if (subType == 0) // BASS
    {
        if (genre == Genre::House)
        {
            cfg.type = (rng.uniform() > 0.45f) ? SynthVoiceType::MoogBass : SynthVoiceType::FmBass;
            cfg.cutoffHz = rng.range (260.0f, 520.0f); cfg.envAmtOct = rng.range (2.0f, 3.6f);
            cfg.decaySec = rng.range (0.14f, 0.28f); cfg.sustain = 0.35f; cfg.subAmt = 0.68f;
            cfg.fmRatio = 1.0f; cfg.fmIndex = rng.range (1.2f, 2.8f); cfg.drive = 0.28f;
            pumpAmt = 0.52f;
        }
        else if (genre == Genre::Techno)
        {
            cfg.type = (rng.uniform() > 0.5f) ? SynthVoiceType::FmBass : (rng.uniform() > 0.5f ? SynthVoiceType::Reese : SynthVoiceType::MoogBass);
            cfg.cutoffHz = rng.range (190.0f, 440.0f); cfg.envAmtOct = rng.range (2.2f, 3.8f);
            cfg.decaySec = rng.range (0.11f, 0.22f); cfg.sustain = 0.28f; cfg.subAmt = 0.72f;
            cfg.fmRatio = 2.0f; cfg.fmIndex = rng.range (1.8f, 3.5f); cfg.drive = 0.52f;
            pumpAmt = 0.78f; revMix = (cfg.type == SynthVoiceType::Reese) ? 0.22f : 0.05f;
        }
        else // Trance rolling 16th bass
        {
            cfg.type = SynthVoiceType::MoogBass;
            cfg.cutoffHz = rng.range (240.0f, 420.0f); cfg.res01 = rng.range (0.28f, 0.48f);
            cfg.envAmtOct = rng.range (3.0f, 4.4f); cfg.decaySec = rng.range (0.085f, 0.14f);
            cfg.sustain = 0.15f; cfg.subAmt = 0.65f; cfg.drive = 0.34f;
            pumpAmt = 0.65f;
        }
    }
    else if (subType == 1) // CHORDS
    {
        cfg.type = (genre == Genre::House) ? ((rng.uniform() > 0.45f) ? SynthVoiceType::M1Organ : SynthVoiceType::SuperSaw)
                                           : SynthVoiceType::SuperSaw;
        cfg.cutoffHz = (genre == Genre::House) ? rng.range (850.0f, 2200.0f)
                     : (genre == Genre::Techno) ? rng.range (650.0f, 1500.0f)
                                                : rng.range (2800.0f, 7500.0f);
        cfg.detune01 = (genre == Genre::Trance) ? rng.range (0.62f, 0.88f) : rng.range (0.35f, 0.60f);
        cfg.envAmtOct = rng.range (1.6f, 2.8f); cfg.decaySec = rng.range (0.24f, 0.55f);
        cfg.sustain = 0.52f; cfg.releaseSec = 0.22f; cfg.subAmt = 0.15f;
        pumpAmt = (genre == Genre::Trance) ? 0.72f : 0.48f;
        revMix = 0.42f; dlyMix = 0.24f;
    }
    else if (subType == 2) // ARP / ACID 303
    {
        if (genre == Genre::Techno)
        {
            cfg.type = SynthVoiceType::Acid303;
            cfg.cutoffHz = rng.range (360.0f, 760.0f); cfg.res01 = rng.range (0.52f, 0.76f);
            cfg.envAmtOct = rng.range (3.4f, 4.8f); cfg.decaySec = rng.range (0.09f, 0.18f);
            cfg.sustain = 0.12f; cfg.drive = rng.range (0.45f, 0.78f);
            pumpAmt = 0.42f; dlyMix = 0.30f; revMix = 0.22f;
        }
        else
        {
            cfg.type = (rng.uniform() > 0.4f) ? SynthVoiceType::FmBell : SynthVoiceType::SuperSaw;
            cfg.cutoffHz = rng.range (720.0f, 1650.0f); cfg.res01 = 0.26f;
            cfg.envAmtOct = rng.range (2.8f, 4.2f); cfg.decaySec = rng.range (0.10f, 0.19f);
            cfg.sustain = 0.14f; cfg.releaseSec = 0.16f; cfg.fmRatio = 2.0f; cfg.fmIndex = 1.9f;
            pumpAmt = 0.30f; dlyMix = 0.42f; revMix = 0.36f;
        }
    }
    else // LEAD
    {
        cfg.type = (genre == Genre::Techno) ? ((rng.uniform() > 0.5f) ? SynthVoiceType::FmBass : SynthVoiceType::SuperSaw)
                                            : SynthVoiceType::SuperSaw;
        cfg.cutoffHz = (genre == Genre::Trance) ? rng.range (3600.0f, 9200.0f) : rng.range (1400.0f, 4200.0f);
        cfg.detune01 = rng.range (0.48f, 0.85f); cfg.res01 = 0.22f;
        cfg.envAmtOct = rng.range (1.8f, 3.0f); cfg.decaySec = rng.range (0.18f, 0.35f);
        cfg.sustain = 0.58f; cfg.releaseSec = 0.20f; cfg.fmRatio = 3.0f; cfg.fmIndex = 2.4f;
        pumpAmt = 0.40f; dlyMix = 0.36f; revMix = 0.38f;
    }

    // Chord degrees over 2 bars (2 chords: i -> VI or i -> VII or i -> iv)
    const int degB = (rng.rangeInt (0, 2) == 0) ? 5 : ((rng.rangeInt (0, 1) == 0) ? 6 : 3);
    const int baseOct = (subType == 0) ? -12 : ((subType == 1) ? 0 : 12);

    // Build groove mask once so pass 1 & pass 2 match exactly
    std::array<int, 32> degPattern {};
    std::array<bool, 32> activeStep {};
    for (int s = 0; s < 32; ++s)
    {
        const int chordDeg = (s < 16) ? 0 : degB;
        if (subType == 0) // Bass
        {
            const int m = s % 16;
            if (genre == Genre::Trance)
                activeStep[s] = (m % 4 != 0); // classic rolling 3-note 16th offbeat bass!
            else if (genre == Genre::House)
                activeStep[s] = (m == 0 || m == 3 || m == 6 || m == 8 || m == 11 || m == 14);
            else
                activeStep[s] = (m % 4 != 0) || (m == 14);
            degPattern[s] = chordDeg + ((m == 15) ? 4 : 0);
        }
        else if (subType == 1) // Chords
        {
            const int m = s % 16;
            activeStep[s] = (m == 0 || m == 6 || m == 11) || (genre == Genre::Trance && m == 0);
            degPattern[s] = chordDeg;
        }
        else if (subType == 2) // Arp / Acid
        {
            static constexpr int kArpIdx[8] = { 0, 2, 4, 7, 4, 2, 6, 4 };
            activeStep[s] = (rng.uniform() > 0.16f);
            degPattern[s] = chordDeg + kArpIdx[s % 8];
        }
        else // Lead hook
        {
            const int m = s % 16;
            activeStep[s] = (m == 0 || m == 3 || m == 6 || m == 8 || m == 10 || m == 12 || m == 14);
            const int motif[8] = { 0, 2, 4, 5, 4, 2, 1, 4 };
            degPattern[s] = chordDeg + motif[(s / 2) % 8];
        }
    }

    for (int pass = 0; pass < 2; ++pass)
    {
        for (int s = 0; s < stepsPerCycle; ++s)
        {
            if (! activeStep[s]) continue;
            const size_t pos = static_cast<size_t> (pass) * cycleLen + static_cast<size_t> (std::llround (s * stepSec * kSampleRate));
            // Gentle EvoSounds-style macro filter sweep across the 2-bar cycle!
            const float macroProg = 0.5f - 0.5f * std::cos (kTwoPi * static_cast<float> (s) / static_cast<float> (stepsPerCycle));
            NoteRenderCfg stepCfg = cfg;
            stepCfg.cutoffHz = clampf (cfg.cutoffHz * (0.72f + macroProg * 1.15f), 90.0f, 14000.0f);

            const int deg = degPattern[s];
            const int octShift = (deg / 7) * 12;
            const int midiNote = key.rootMidi + baseOct + key.minorIntervals[deg % 7] + octShift;
            const float dur = static_cast<float> (stepSec * (subType == 1 ? 2.4 : (subType == 3 ? 1.65 : 0.78)));

            if (subType == 1)
            {
                // Minor 7th / 9th club chord voicing
                const int chordNotes[4] = { midiNote, midiNote + 3, midiNote + 7, midiNote + (genre == Genre::House ? 10 : 12) };
                for (int c = 0; c < 4; ++c)
                    renderSynthNote (full, pos, dur, midiToHz (static_cast<float> (chordNotes[c])), 0.48f, stepCfg, rng);
            }
            else
            {
                const float vel = (s % 4 == 0) ? 0.96f : ((s % 2 == 1) ? 0.76f : 0.86f);
                renderSynthNote (full, pos, dur, midiToHz (static_cast<float> (midiNote)), vel, stepCfg, rng);
            }
        }
    }

    // Apply club FX: dotted-1/8th ping-pong delay + reverb + sidechain pump
    PingPongDelay dly; dly.init (1.5);
    const double dlyMul = dlyDotted ? 0.75 : 0.5;
    dly.setTimeSamples (static_cast<size_t> (std::llround (dlyMul * 60.0 / bpm * kSampleRate)));
    StereoReverb rev; rev.init (genre == Genre::Trance ? 0.86f : 0.62f, genre == Genre::Trance ? 0.25f : 0.42f);
    const double beatsPerSample = bpm / (60.0 * kSampleRate);

    for (size_t i = 0; i < cycleLen * 2; ++i)
    {
        float L = full.L[i], R = full.R[i];
        if (dlyMix > 0.01f) dly.process (L, R, dlyMix, 0.38f);
        if (revMix > 0.01f) rev.process (L, R, revMix);
        if (pumpAmt > 0.01f)
        {
            const float sc = sidechainGain (static_cast<double> (i) * beatsPerSample, pumpAmt);
            L *= sc; R *= sc;
        }
        full.L[i] = L; full.R[i] = R;
    }

    StereoBuffer out (cycleLen);
    std::copy (full.L.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.L.end(), out.L.begin());
    std::copy (full.R.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.R.end(), out.R.begin());
    return out;
}

// Synth One-Shots (Bass, Pluck, Chord Stab, Lead/EarCandy)
inline StereoBuffer renderSynthOneShot (Genre genre, int cat, Rng& rng, int keyIdx)
{
    const auto& key = kClubKeys[static_cast<size_t> (keyIdx % kClubKeys.size())];
    const float dur = (cat == 0) ? 0.65f : ((cat == 1) ? 0.75f : 1.15f);
    const size_t totalLen = static_cast<size_t> ((dur + 0.55f) * kSampleRateF);
    StereoBuffer buf (totalLen);

    NoteRenderCfg cfg;
    if (cat == 0) // Bass Shot
    {
        cfg.type = (genre == Genre::House) ? ((rng.uniform() > 0.5f) ? SynthVoiceType::MoogBass : SynthVoiceType::FmBass)
                 : (genre == Genre::Techno) ? ((rng.uniform() > 0.4f) ? SynthVoiceType::FmBass : SynthVoiceType::Reese)
                                            : SynthVoiceType::MoogBass;
        cfg.cutoffHz = rng.range (260.0f, 880.0f); cfg.envAmtOct = rng.range (2.5f, 4.2f);
        cfg.decaySec = rng.range (0.18f, 0.36f); cfg.sustain = 0.25f; cfg.releaseSec = 0.18f;
        cfg.subAmt = 0.72f; cfg.drive = rng.range (0.25f, 0.65f); cfg.fmIndex = rng.range (1.5f, 3.6f);
        renderSynthNote (buf, 0, dur * 0.58f, midiToHz (static_cast<float> (key.rootMidi - 12)), 0.96f, cfg, rng);
    }
    else if (cat == 1) // Pluck / Bell Shot
    {
        cfg.type = (rng.uniform() > 0.45f) ? SynthVoiceType::FmBell : SynthVoiceType::SuperSaw;
        cfg.cutoffHz = rng.range (480.0f, 1450.0f); cfg.envAmtOct = rng.range (3.0f, 4.6f);
        cfg.decaySec = rng.range (0.14f, 0.28f); cfg.sustain = 0.05f; cfg.releaseSec = 0.32f;
        cfg.detune01 = rng.range (0.38f, 0.72f); cfg.fmRatio = (genre == Genre::Techno) ? 3.0f : 2.0f;
        cfg.fmIndex = rng.range (1.8f, 3.2f);
        renderSynthNote (buf, 0, 0.28f, midiToHz (static_cast<float> (key.rootMidi + 12)), 0.94f, cfg, rng);
    }
    else if (cat == 2) // Chord / Rave Stab
    {
        cfg.type = (genre == Genre::House) ? SynthVoiceType::M1Organ : SynthVoiceType::SuperSaw;
        cfg.cutoffHz = (genre == Genre::Techno) ? rng.range (1200.0f, 3200.0f) : rng.range (2200.0f, 6800.0f);
        cfg.detune01 = rng.range (0.55f, 0.88f); cfg.envAmtOct = 2.6f; cfg.decaySec = 0.24f;
        cfg.sustain = 0.35f; cfg.releaseSec = 0.35f; cfg.drive = (genre == Genre::Techno) ? 0.55f : 0.20f;
        const int chord[4] = { key.rootMidi, key.rootMidi + 3, key.rootMidi + 7, key.rootMidi + 10 };
        for (int c = 0; c < 4; ++c)
            renderSynthNote (buf, 0, 0.34f, midiToHz (static_cast<float> (chord[c])), 0.56f, cfg, rng);
    }
    else // Lead / EarCandy Shot
    {
        cfg.type = (rng.uniform() > 0.45f) ? SynthVoiceType::VocalFrm : SynthVoiceType::SuperSaw;
        cfg.cutoffHz = rng.range (2200.0f, 7500.0f); cfg.detune01 = 0.72f;
        cfg.envAmtOct = 2.2f; cfg.decaySec = 0.32f; cfg.sustain = 0.48f; cfg.releaseSec = 0.38f;
        renderSynthNote (buf, 0, 0.52f, midiToHz (static_cast<float> (key.rootMidi + 12)), 0.90f, cfg, rng);
    }

    StereoReverb rev; rev.init (0.72f, 0.30f);
    const float wet = (cat == 0) ? 0.08f : 0.36f;
    for (size_t i = 0; i < totalLen; ++i) rev.process (buf.L[i], buf.R[i], wet);
    return buf;
}

// FX & Atmospheres (0=4-bar Atmosphere, 1=2-bar Uplifter, 2=2-bar Downlifter, 3=Impact/Sweep)
inline StereoBuffer renderFxSample (Genre genre, int fxType, Rng& rng, double bpm, int keyIdx)
{
    const auto& key = kClubKeys[static_cast<size_t> (keyIdx % kClubKeys.size())];

    if (fxType == 0) // 4-bar seamless evolving Atmosphere drone
    {
        const size_t cycleLen = static_cast<size_t> (std::llround (4.0 * 4.0 * 60.0 / bpm * kSampleRate));
        StereoBuffer full (cycleLen * 2);
        const float root = midiToHz (static_cast<float> (key.rootMidi));
        const float freqs[4] = { root * 0.5f, root, root * 1.189f, root * 1.498f }; // root + min3 + fifth
        float ph[4] = { rng.uniform(), rng.uniform(), rng.uniform(), rng.uniform() };
        SvFilter lpL, lpR;
        StereoReverb rev; rev.init (0.90f, 0.25f);

        for (size_t i = 0; i < cycleLen * 2; ++i)
        {
            const float prog = static_cast<float> (i % cycleLen) / static_cast<float> (cycleLen);
            const float lfo = 0.5f + 0.5f * std::sin (prog * kTwoPi);
            float padL = 0.0f, padR = 0.0f;
            for (int v = 0; v < 4; ++v)
            {
                const float dt = freqs[v] / kSampleRateF;
                const float s = (genre == Genre::Techno) ? (blepSaw (ph[v], dt) * 0.65f + std::sin (ph[v] * kTwoPi) * 0.35f)
                                                         : (std::sin (ph[v] * kTwoPi) * 0.55f + blepSaw (ph[v], dt) * 0.45f);
                const float pan = (v % 2 == 0) ? -0.45f : 0.45f;
                padL += s * 0.24f * (1.0f - pan * 0.5f);
                padR += s * 0.24f * (1.0f + pan * 0.5f);
                ph[v] += dt * (1.0f + (v - 1.5f) * 0.0025f);
                if (ph[v] >= 1.0f) ph[v] -= 1.0f;
            }
            const float noise = rng.whiteNoise() * (genre == Genre::Techno ? 0.14f : 0.07f);
            const float cut = (genre == Genre::Techno ? 380.0f : 650.0f) + lfo * 1450.0f;
            float L = lpL.process (padL + noise * 0.4f, cut, 0.25f, 0);
            float R = lpR.process (padR - noise * 0.4f, cut * 1.04f, 0.25f, 0);
            rev.process (L, R, 0.65f);
            full.L[i] = L; full.R[i] = R;
        }
        StereoBuffer out (cycleLen);
        std::copy (full.L.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.L.end(), out.L.begin());
        std::copy (full.R.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.R.end(), out.R.begin());
        return out;
    }

    if (fxType == 1) // 2-bar BPM-synced Uplifter
    {
        const size_t len = static_cast<size_t> (std::llround (2.0 * 4.0 * 60.0 / bpm * kSampleRate));
        StereoBuffer buf (len);
        SvFilter bpL, bpR;
        float ph = 0.0f;
        const float startHz = midiToHz (static_cast<float> (key.rootMidi));
        for (size_t i = 0; i < len; ++i)
        {
            const float p = static_cast<float> (i) / static_cast<float> (len);
            const float amp = p * p;
            const float cut = 220.0f * std::pow (38.0f, p);
            const float f = startHz * std::pow (4.0f, p);
            ph += f / kSampleRateF; if (ph >= 1.0f) ph -= 1.0f;
            const float tone = blepSaw (ph, f / kSampleRateF) * 0.35f;
            const float nL = bpL.process (rng.whiteNoise() + tone, cut, 0.45f, 2);
            const float nR = bpR.process (rng.whiteNoise() + tone, cut * 1.05f, 0.45f, 2);
            buf.L[i] = nL * amp; buf.R[i] = nR * amp;
        }
        return buf;
    }

    if (fxType == 2) // 2-bar Downlifter
    {
        const size_t len = static_cast<size_t> (std::llround (2.0 * 4.0 * 60.0 / bpm * kSampleRate));
        StereoBuffer buf (len);
        SvFilter lpL, lpR;
        float ph = 0.0f;
        const float startHz = midiToHz (static_cast<float> (key.rootMidi + 24));
        for (size_t i = 0; i < len; ++i)
        {
            const float p = static_cast<float> (i) / static_cast<float> (len);
            const float amp = (1.0f - p) * (1.0f - p) * clampf (p / 0.01f, 0.0f, 1.0f);
            const float cut = 9500.0f * std::pow (0.025f, p);
            const float f = startHz * std::pow (0.15f, p);
            ph += f / kSampleRateF; if (ph >= 1.0f) ph -= 1.0f;
            const float sub = std::sin (ph * kTwoPi) * 0.42f;
            const float nL = lpL.process (rng.whiteNoise() + sub, cut, 0.30f, 0);
            const float nR = lpR.process (rng.whiteNoise() + sub, cut * 0.96f, 0.30f, 0);
            buf.L[i] = nL * amp; buf.R[i] = nR * amp;
        }
        return buf;
    }

    // Impact / Reverse Sweep
    const size_t len = static_cast<size_t> (2.4f * kSampleRateF);
    StereoBuffer buf (len);
    const bool isReverse = (rng.uniform() > 0.55f);
    StereoReverb rev; rev.init (0.88f, 0.32f);
    SvFilter lp;
    float ph = 0.0f;
    for (size_t i = 0; i < len; ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        if (! isReverse)
        {
            const float f = 42.0f + 160.0f * std::exp (-t / 0.08f);
            ph += f / kSampleRateF; if (ph >= 1.0f) ph -= 1.0f;
            const float sub = std::sin (ph * kTwoPi) * std::exp (-t / 0.55f) * 0.9f;
            const float crash = lp.process (rng.whiteNoise(), 6800.0f * std::exp (-t / 0.9f) + 400.0f, 0.1f, 0)
                              * std::exp (-t / 0.72f) * 0.75f;
            float L = sub + crash, R = sub + crash * 0.92f;
            rev.process (L, R, 0.45f);
            buf.L[i] = L; buf.R[i] = R;
        }
        else
        {
            const float p = static_cast<float> (i) / static_cast<float> (len);
            const float env = p * p * p;
            const float n = lp.process (rng.whiteNoise(), 1500.0f + p * 8500.0f, 0.25f, 0);
            buf.L[i] = n * env; buf.R[i] = n * env * 0.95f;
        }
    }
    return buf;
}

} // namespace sf
