#pragma once

#include "DspCore.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace sf
{
enum class Genre { House = 0, Techno = 1, Trance = 2 };

struct DrumAdd
{
    static void addSample (StereoBuffer& buf, size_t pos, float l, float r) noexcept
    {
        if (pos < buf.size())
        {
            buf.L[pos] += l;
            buf.R[pos] += r;
        }
    }
};

// Tuned multi-layer kick (click + pitch-swept sine/tri body + soft saturation)
inline void renderKick (StereoBuffer& buf, size_t startIdx, Rng& rng,
                        float bodyHz, float startMul, float sweepSec,
                        float decaySec, float clickAmt, float driveAmt,
                        float gain = 1.0f, float tailLimitSec = 0.0f)
{
    const float maxSec = (tailLimitSec > 0.05f) ? tailLimitSec : std::max (0.28f, decaySec * 2.2f);
    const size_t len = static_cast<size_t> (maxSec * kSampleRateF);
    float phase = 0.0f;
    float lpClick = 0.0f;
    const float tone = rng.range (0.2f, 0.7f);

    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        // Double exponential pitch envelope for tight club punch
        const float fFast = (bodyHz * startMul) * std::exp (-t / std::max (0.004f, sweepSec * 0.35f));
        const float fSlow = (bodyHz * 1.45f) * std::exp (-t / std::max (0.025f, sweepSec));
        const float freq = bodyHz + fFast + fSlow;
        phase += freq / kSampleRateF;
        if (phase >= 1.0f) phase -= 1.0f;

        const float amp = std::exp (-t / std::max (0.06f, decaySec)) * clampf (t / 0.0012f, 0.0f, 1.0f);
        float body = std::sin (phase * kTwoPi);
        // Subtle 2nd harmonic warmth
        body += 0.09f * tone * std::sin (phase * kTwoPi * 2.0f) * std::exp (-t / 0.08f);
        body *= amp;

        // Transient beater click
        float click = 0.0f;
        if (t < 0.014f)
        {
            const float n = rng.whiteNoise();
            lpClick += 0.45f * (n - lpClick);
            const float clickSine = std::sin (t * kTwoPi * (1800.0f + tone * 2600.0f));
            click = (0.55f * clickSine + 0.45f * (n - lpClick * 0.5f)) * std::exp (-t / 0.0032f) * clickAmt;
        }

        float s = (body + click) * (1.0f + driveAmt * 2.4f);
        s = std::tanh (s) / std::tanh (1.0f + driveAmt * 0.75f);
        DrumAdd::addSample (buf, startIdx + i, s * gain, s * gain);
    }
}

// Multi-tap layered stereo club clap
inline void renderClap (StereoBuffer& buf, size_t startIdx, Rng& rng,
                        float bpHz, float decaySec, float spread, float grit, float gain = 0.85f)
{
    const size_t len = static_cast<size_t> (std::max (0.18f, decaySec * 2.6f) * kSampleRateF);
    SvFilter bpL, bpR;
    const float tapOffsets[4] = { 0.0f, rng.range (0.008f, 0.013f), rng.range (0.019f, 0.026f), rng.range (0.030f, 0.038f) };

    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        float env = 0.0f;
        for (int k = 0; k < 3; ++k)
        {
            const float dt = t - tapOffsets[k];
            if (dt >= 0.0f)
                env += std::exp (-dt / 0.0055f) * (0.72f + 0.12f * k);
        }
        const float dtTail = t - tapOffsets[3];
        if (dtTail >= 0.0f)
            env += 0.95f * std::exp (-dtTail / std::max (0.035f, decaySec));

        const float nM = rng.whiteNoise();
        const float nS = rng.whiteNoise() * spread;
        float xL = bpL.process (nM + nS * 0.45f, bpHz, 0.25f, 2);
        float xR = bpR.process (nM - nS * 0.45f, bpHz * 1.03f, 0.25f, 2);

        if (grit > 0.01f)
        {
            const float drv = 1.0f + grit * 2.2f;
            xL = std::tanh (xL * drv);
            xR = std::tanh (xR * drv);
        }
        // Subtle body thump underneath
        const float thump = std::sin (t * kTwoPi * 210.0f) * std::exp (-t / 0.022f) * 0.18f;
        DrumAdd::addSample (buf, startIdx + i, (xL * env + thump) * gain, (xR * env + thump) * gain);
    }
}

// Punchy synthesized snare (tuned body + crisp bandpass noise + transient snap)
inline void renderSnare (StereoBuffer& buf, size_t startIdx, Rng& rng,
                         float toneHz, float decaySec, float snappy, float drive, float gain = 0.9f)
{
    const size_t len = static_cast<size_t> (std::max (0.16f, decaySec * 2.5f) * kSampleRateF);
    SvFilter hpL, hpR;
    float phase = 0.0f;
    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        const float f = toneHz * (1.0f + 1.4f * std::exp (-t / 0.012f));
        phase += f / kSampleRateF;
        if (phase >= 1.0f) phase -= 1.0f;

        const float body = std::sin (phase * kTwoPi) * std::exp (-t / std::max (0.045f, decaySec * 0.6f)) * 0.72f;
        const float nL = hpL.process (rng.whiteNoise(), 1500.0f + toneHz * 2.0f, 0.18f, 1);
        const float nR = hpR.process (rng.whiteNoise(), 1550.0f + toneHz * 2.0f, 0.18f, 1);
        const float nEnv = std::exp (-t / std::max (0.035f, decaySec)) * snappy;

        const float drv = 1.0f + drive * 1.8f;
        float outL = std::tanh ((body + nL * nEnv * 0.95f) * drv);
        float outR = std::tanh ((body + nR * nEnv * 0.95f) * drv);
        DrumAdd::addSample (buf, startIdx + i, outL * gain, outR * gain);
    }
}

// 909-inspired 6-oscillator metallic hi-hat / ride
inline void renderHat (StereoBuffer& buf, size_t startIdx, Rng& rng,
                       float decaySec, float pitchMul, float pan, bool isRide, float gain = 0.55f)
{
    const size_t len = static_cast<size_t> (std::max (0.05f, decaySec * 3.0f) * kSampleRateF);
    static constexpr float kRatios[6] = { 263.0f, 400.0f, 421.0f, 474.0f, 587.0f, 845.0f };
    float phases[6] = { rng.uniform(), rng.uniform(), rng.uniform(), rng.uniform(), rng.uniform(), rng.uniform() };
    SvFilter hp, bp;
    const float gL = 0.707f * (1.0f - pan * 0.45f);
    const float gR = 0.707f * (1.0f + pan * 0.45f);

    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        float metal = 0.0f;
        for (int k = 0; k < 6; ++k)
        {
            phases[k] += (kRatios[k] * pitchMul * (isRide ? 1.55f : 1.0f)) / kSampleRateF;
            if (phases[k] >= 1.0f) phases[k] -= 1.0f;
            metal += (phases[k] < 0.5f) ? 0.16f : -0.16f;
        }
        const float noise = rng.whiteNoise() * (isRide ? 0.35f : 0.65f);
        float sig = bp.process (metal + noise, (isRide ? 8200.0f : 9200.0f) * clampf (pitchMul, 0.7f, 1.35f), isRide ? 0.35f : 0.18f, 2);
        sig = hp.process (sig, isRide ? 4500.0f : 5600.0f, 0.05f, 1);

        const float env = std::exp (-t / std::max (0.015f, decaySec)) * clampf (t / 0.0008f, 0.0f, 1.0f);
        const float s = std::tanh (sig * env * 1.45f);
        DrumAdd::addSample (buf, startIdx + i, s * gL * gain, s * gR * gain);
    }
}

// Organic shaker hit with soft rounded envelope
inline void renderShaker (StereoBuffer& buf, size_t startIdx, Rng& rng,
                          float attackSec, float decaySec, float bpHz, float pan, float gain = 0.45f)
{
    const size_t len = static_cast<size_t> (std::max (0.05f, attackSec + decaySec * 3.0f) * kSampleRateF);
    SvFilter bp;
    const float gL = 0.707f * (1.0f - pan * 0.55f);
    const float gR = 0.707f * (1.0f + pan * 0.55f);
    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        const float env = (t < attackSec)
            ? (t / std::max (0.001f, attackSec))
            : std::exp (-(t - attackSec) / std::max (0.012f, decaySec));
        const float s = bp.process (rng.whiteNoise(), bpHz, 0.22f, 2) * env;
        DrumAdd::addSample (buf, startIdx + i, s * gL * gain, s * gR * gain);
    }
}

// Tuned Tom / Conga / Industrial FM Perc / Rimshot / Crash
inline void renderPerc (StereoBuffer& buf, size_t startIdx, Rng& rng,
                        int type, float pitchHz, float decaySec, float pan, float gain = 0.75f)
{
    const size_t len = static_cast<size_t> (std::max (0.09f, decaySec * 2.8f) * kSampleRateF);
    float p = 0.0f, mp = 0.0f;
    SvFilter hp;
    const float gL = 0.707f * (1.0f - pan * 0.5f);
    const float gR = 0.707f * (1.0f + pan * 0.5f);

    for (size_t i = 0; i < len && (startIdx + i) < buf.size(); ++i)
    {
        const float t = static_cast<float> (i) / kSampleRateF;
        float s = 0.0f;
        if (type == 0) // Tom / Conga
        {
            const float f = pitchHz * (1.0f + 1.35f * std::exp (-t / 0.018f));
            p += f / kSampleRateF; if (p >= 1.0f) p -= 1.0f;
            s = std::sin (p * kTwoPi) * std::exp (-t / decaySec);
            s += 0.25f * rng.whiteNoise() * std::exp (-t / 0.004f);
        }
        else if (type == 1) // Industrial FM metallic clang
        {
            p += pitchHz / kSampleRateF; if (p >= 1.0f) p -= 1.0f;
            mp += (pitchHz * 2.71f) / kSampleRateF; if (mp >= 1.0f) mp -= 1.0f;
            const float idx = 3.2f * std::exp (-t / (decaySec * 0.6f));
            s = std::sin (p * kTwoPi + std::sin (mp * kTwoPi) * idx) * std::exp (-t / decaySec);
            s = std::tanh (s * 1.6f);
        }
        else if (type == 2) // Rimshot / woodblock
        {
            p += pitchHz / kSampleRateF; if (p >= 1.0f) p -= 1.0f;
            s = (std::sin (p * kTwoPi) * 0.7f + std::sin (p * kTwoPi * 1.62f) * 0.45f) * std::exp (-t / std::min (decaySec, 0.045f));
            s += rng.whiteNoise() * std::exp (-t / 0.002f) * 0.5f;
        }
        else // Crash / shimmer cymbal
        {
            const float n = hp.process (rng.whiteNoise(), 3200.0f, 0.15f, 1);
            s = n * std::exp (-t / std::max (0.35f, decaySec)) * clampf (t / 0.005f, 0.0f, 1.0f);
        }
        DrumAdd::addSample (buf, startIdx + i, s * gL * gain, s * gR * gain);
    }
}

// Techno rumble kick loop: kick -> stereo reverb -> LP 165Hz -> soft overdrive -> sidechain pump
inline StereoBuffer renderRumbleKickLoop (Rng& rng, double bpm, int bars, int rootMidi)
{
    const size_t cycleLen = static_cast<size_t> (std::llround (bars * 4.0 * 60.0 / bpm * kSampleRate));
    StereoBuffer full (cycleLen * 2); // 2-pass wrap-around!
    const float bodyHz = midiToHz (static_cast<float> (rootMidi - 12)); // ~41-65 Hz
    const float kickDrive = rng.range (0.28f, 0.68f);
    const float kickClick = rng.range (0.45f, 0.85f);
    const float kickDecay = rng.range (0.14f, 0.24f);

    StereoBuffer dry (cycleLen * 2);
    const size_t beatSamples = static_cast<size_t> (std::llround (60.0 / bpm * kSampleRate));
    const int totalBeats = bars * 4 * 2;
    for (int b = 0; b < totalBeats; ++b)
        renderKick (dry, static_cast<size_t> (b) * beatSamples, rng, bodyHz, 3.6f, 0.042f, kickDecay, kickClick, kickDrive, 0.95f, 0.42f);

    StereoReverb rev;
    rev.init (rng.range (0.62f, 0.88f), rng.range (0.45f, 0.72f));
    SvFilter rumbleLpL, rumbleLpR;
    const float lpCut = rng.range (115.0f, 185.0f);
    const float rumDrive = rng.range (2.2f, 4.2f);
    const float rumMix = rng.range (0.45f, 0.78f);
    const double beatsPerSample = bpm / (60.0 * kSampleRate);

    for (size_t i = 0; i < cycleLen * 2; ++i)
    {
        float rL = dry.L[i], rR = dry.R[i];
        rev.process (rL, rR, 1.35f);
        rL = rumbleLpL.process (rL, lpCut, 0.20f, 0);
        rR = rumbleLpR.process (rR, lpCut, 0.20f, 0);
        rL = std::tanh (rL * rumDrive);
        rR = std::tanh (rR * rumDrive);
        const float sc = sidechainGain (static_cast<double> (i) * beatsPerSample, 0.92f);
        full.L[i] = dry.L[i] + rL * sc * rumMix;
        full.R[i] = dry.R[i] + rR * sc * rumMix;
    }

    StereoBuffer out (cycleLen);
    std::copy (full.L.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.L.end(), out.L.begin());
    std::copy (full.R.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.R.end(), out.R.begin());
    return out;
}

// Stemmed rhythmic drum loops with 2-pass seamless wrap-around
// loopType: 0=Full, 1=Top, 2=Shaker/OffbeatHat, 3=Perc/Industrial, 4=Fill
inline StereoBuffer renderDrumLoop (Genre genre, int loopType, Rng& rng, double bpm, int bars, int keyRootMidi)
{
    const size_t cycleLen = static_cast<size_t> (std::llround (bars * 4.0 * 60.0 / bpm * kSampleRate));
    const bool isFill = (loopType == 4);
    const int passes = isFill ? 1 : 2;
    StereoBuffer full (cycleLen * static_cast<size_t> (passes));

    const float swing = (genre == Genre::House) ? rng.range (0.14f, 0.26f)
                      : (genre == Genre::Techno) ? rng.range (0.0f, 0.08f)
                                                 : rng.range (0.0f, 0.04f);
    const int stepsPerCycle = bars * 16;
    const double stepSec = (60.0 / bpm) * 0.25;

    const float kickHz = midiToHz (static_cast<float> (keyRootMidi - (genre == Genre::Trance ? 11 : 12)));
    const float clapHz = (genre == Genre::House) ? rng.range (1100.0f, 1650.0f)
                       : (genre == Genre::Techno) ? rng.range (850.0f, 1450.0f)
                                                  : rng.range (1400.0f, 2200.0f);
    const float hatPitch = rng.range (0.86f, 1.18f);
    const float shakerHz = rng.range (6200.0f, 9600.0f);
    const float percPitch = midiToHz (static_cast<float> (keyRootMidi + rng.rangeInt (0, 12)));

    auto stepPos = [&] (int passIdx, int step) -> size_t
    {
        double t = static_cast<double> (step) * stepSec;
        if ((step & 1) == 1)
            t += stepSec * swing;
        return static_cast<size_t> (passIdx) * cycleLen + std::min (cycleLen - 1, static_cast<size_t> (std::llround (t * kSampleRate)));
    };

    if (isFill)
    {
        if (genre == Genre::Trance)
        {
            // Classic accelerating 8th -> 16th -> 32nd pitch-rising trance snare buildup!
            const float snTone = rng.range (190.0f, 260.0f);
            double t = 0.0;
            const double barSec = 4.0 * 60.0 / bpm;
            while (t < barSec - 0.01)
            {
                const float prog = static_cast<float> (t / barSec);
                const double div = (prog < 0.25f) ? 0.5 : ((prog < 0.65f) ? 0.25 : 0.125);
                const size_t pos = static_cast<size_t> (std::llround (t * kSampleRate));
                renderSnare (full, pos, rng, snTone * (1.0f + prog * 0.55f), 0.10f * (1.0f - prog * 0.35f),
                             0.75f, 0.2f + prog * 0.4f, 0.42f + prog * 0.55f);
                if (prog > 0.72f)
                    renderHat (full, pos, rng, 0.06f, 1.0f + prog * 0.3f, rng.bipolar() * 0.5f, false, 0.22f);
                t += div * (60.0 / bpm);
            }
        }
        else
        {
            // House / Techno tom, clap, and snare drop fill
            for (int s = 0; s < 16; ++s)
            {
                const size_t pos = stepPos (0, s);
                if (s == 0 || s == 4 || s == 8)
                    renderKick (full, pos, rng, kickHz, 3.2f, 0.036f, 0.16f, 0.5f, 0.25f, 0.7f, 0.28f);
                if (s >= 8 && (s % 2 == 0 || s >= 12))
                    renderSnare (full, pos, rng, 175.0f + s * 6.0f, 0.11f, 0.7f, 0.25f, 0.45f + (s / 16.0f) * 0.45f);
                if (s == 10 || s == 11 || s == 13 || s == 14)
                    renderPerc (full, pos, rng, genre == Genre::Techno ? 1 : 0, percPitch * (1.0f + (s - 10) * 0.12f), 0.14f, rng.bipolar() * 0.6f, 0.58f);
                if (s == 15)
                    renderClap (full, pos, rng, clapHz, 0.14f, 0.7f, 0.3f, 0.78f);
            }
        }
        return full;
    }

    for (int pass = 0; pass < passes; ++pass)
    {
        for (int s = 0; s < stepsPerCycle; ++s)
        {
            const int m = s % 16;
            const size_t pos = stepPos (pass, s);

            // Kick on 4-on-the-floor (Full loop only)
            if (loopType == 0 && (m % 4 == 0))
            {
                renderKick (full, pos, rng, kickHz,
                            genre == Genre::Techno ? 3.8f : 3.2f,
                            genre == Genre::Trance ? 0.028f : 0.038f,
                            genre == Genre::House ? 0.22f : 0.18f,
                            genre == Genre::Trance ? 0.85f : 0.55f,
                            genre == Genre::Techno ? 0.52f : 0.22f,
                            0.95f, 0.38f);
            }

            // Clap / Snare on beats 2 & 4 (Full or Top loop)
            if ((loopType == 0 || loopType == 1) && (m == 4 || m == 12))
            {
                renderClap (full, pos, rng, clapHz,
                            genre == Genre::Trance ? 0.16f : 0.12f,
                            0.72f, genre == Genre::Techno ? 0.45f : 0.18f,
                            0.62f + rng.range (-0.06f, 0.08f));
                if (genre != Genre::House || rng.uniform() > 0.4f)
                    renderSnare (full, pos, rng, 185.0f, 0.095f, 0.65f, 0.22f, 0.28f);
            }

            // Offbeat 909 Open Hat (Full, Top, or Shaker/OffbeatHat)
            if ((loopType == 0 || loopType == 1 || loopType == 2) && (m % 4 == 2))
            {
                const float ohDec = (genre == Genre::Trance) ? rng.range (0.14f, 0.24f) : rng.range (0.11f, 0.19f);
                renderHat (full, pos, rng, ohDec, hatPitch, (loopType == 2 ? rng.bipolar() * 0.25f : 0.05f), false,
                           (genre == Genre::Trance && loopType == 2) ? 0.58f : 0.46f);
            }

            // Closed hats / Driving rides (Top & Shaker loops)
            if (loopType == 1 || loopType == 2 || (loopType == 0 && genre != Genre::House))
            {
                const bool playClosed = (loopType == 2) || (genre == Genre::Techno) || (m % 2 == 1) || (rng.uniform() > 0.42f);
                if (playClosed)
                {
                    const float vel = (m % 4 == 2) ? 0.36f : ((m % 2 == 1) ? 0.28f : 0.19f);
                    if (genre == Genre::House && loopType == 2)
                        renderShaker (full, pos, rng, 0.004f, rng.range (0.032f, 0.062f), shakerHz, std::sin (s * 0.9f) * 0.42f, vel * 1.4f);
                    else if (genre == Genre::Techno && loopType == 2 && (m % 4 == 2 || m % 2 == 0))
                        renderHat (full, pos, rng, rng.range (0.14f, 0.26f), hatPitch * 1.05f, rng.bipolar() * 0.25f, true, vel * 1.25f);
                    else
                        renderHat (full, pos, rng, rng.range (0.025f, 0.052f), hatPitch * rng.range (0.94f, 1.06f), rng.bipolar() * 0.28f, false, vel);
                }
            }

            // Syncopated perc / industrial modular accents
            if (loopType == 3 || (loopType == 0 && rng.uniform() > 0.72f))
            {
                const bool hit = (loopType == 3)
                    ? ((m == 3 || m == 6 || m == 10 || m == 14 || m == 15) || rng.uniform() > 0.58f)
                    : (m == 7 || m == 14 || m == 15);
                if (hit)
                {
                    const int pType = (genre == Genre::Techno) ? 1 : (rng.uniform() > 0.4f ? 0 : 2);
                    const float noteShift = static_cast<float> ((m % 3 == 0) ? 0 : ((m % 5 == 0) ? 7 : 12));
                    renderPerc (full, pos, rng, pType, percPitch * std::pow (2.0f, noteShift / 12.0f),
                                rng.range (0.06f, 0.19f), rng.bipolar() * 0.68f, loopType == 3 ? 0.66f : 0.34f);
                }
            }
        }
    }

    StereoBuffer out (cycleLen);
    std::copy (full.L.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.L.end(), out.L.begin());
    std::copy (full.R.begin() + static_cast<std::ptrdiff_t> (cycleLen), full.R.end(), out.R.begin());
    return out;
}

} // namespace sf
