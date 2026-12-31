#pragma once

#include "WavWriter.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace sf
{
// Deterministic fast PRNG seeded per sample job so every sample is unique yet reproducible
struct Rng
{
    uint64_t state;
    explicit Rng (uint64_t seed) noexcept : state (seed ? seed : 0x9E3779B97F4A7C15ULL) {}

    uint64_t nextU64() noexcept
    {
        uint64_t x = state;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        state = x;
        return x;
    }

    float uniform() noexcept // [0, 1)
    {
        return static_cast<float> ((nextU64() >> 40) * (1.0 / 16777216.0));
    }

    float bipolar() noexcept // [-1, 1)
    {
        return uniform() * 2.0f - 1.0f;
    }

    float range (float lo, float hi) noexcept
    {
        return lo + uniform() * (hi - lo);
    }

    int rangeInt (int lo, int hiInclusive) noexcept
    {
        if (hiInclusive <= lo) return lo;
        return lo + static_cast<int> (nextU64() % static_cast<uint64_t> (hiInclusive - lo + 1));
    }

    float whiteNoise() noexcept { return bipolar(); }
};

inline float midiToHz (float note) noexcept
{
    return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
}

inline float polyBlep (float t, float dt) noexcept
{
    if (dt <= 0.0f) return 0.0f;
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

inline float blepSaw (float phase, float dt) noexcept
{
    return 2.0f * phase - 1.0f - polyBlep (phase, dt);
}

inline float blepPulse (float phase, float dt, float pw = 0.5f) noexcept
{
    float p = (phase < pw) ? 1.0f : -1.0f;
    p += polyBlep (phase, dt);
    float s = phase - pw;
    if (s < 0.0f) s += 1.0f;
    p -= polyBlep (s, dt);
    return p;
}

inline float triWave (float phase) noexcept
{
    return 2.0f * std::abs (2.0f * phase - 1.0f) - 1.0f;
}

// Numerically safe Chamberlin/TPT-style state-variable filter with internal soft clipping
struct SvFilter
{
    float ic1eq = 0.0f;
    float ic2eq = 0.0f;

    void reset() noexcept { ic1eq = 0.0f; ic2eq = 0.0f; }

    // mode: 0=LP, 1=HP, 2=BP
    float process (float x, float cutoffHz, float resonance01, int mode = 0) noexcept
    {
        const float fc = clampf (cutoffHz, 25.0f, kSampleRateF * 0.42f);
        const float q = clampf (0.65f + resonance01 * 8.5f, 0.55f, 10.0f);
        const float g = std::tan (kPi * fc / kSampleRateF);
        const float k = 1.0f / q;
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = clampf (2.0f * v1 - ic1eq, -8.0f, 8.0f);
        ic2eq = clampf (2.0f * v2 - ic2eq, -8.0f, 8.0f);

        if (mode == 0) return v2;               // LP
        if (mode == 1) return x - k * v1 - v2;  // HP
        return v1;                              // BP
    }
};

// 24 dB/oct ladder-style cascaded SVF with soft interstage analog saturation
struct Ladder24
{
    SvFilter s1, s2;
    void reset() noexcept { s1.reset(); s2.reset(); }
    float process (float x, float cutoffHz, float res01, float drive = 1.1f) noexcept
    {
        float y = s1.process (x, cutoffHz, res01 * 0.9f, 0);
        y = std::tanh (y * drive);
        return s2.process (y, cutoffHz, res01 * 0.45f, 0);
    }
};

// Stereo tempo-synced ping-pong delay with HPF damping
struct PingPongDelay
{
    std::vector<float> bufL, bufR;
    size_t writePos = 0;
    size_t delaySamples = 11025;
    float lpL = 0.0f, lpR = 0.0f;
    float hpL = 0.0f, hpR = 0.0f;

    void init (double maxSec = 1.5)
    {
        const size_t n = static_cast<size_t> (maxSec * kSampleRate) + 16;
        bufL.assign (n, 0.0f);
        bufR.assign (n, 0.0f);
        writePos = 0;
        lpL = lpR = hpL = hpR = 0.0f;
    }

    void setTimeSamples (size_t samples) noexcept
    {
        delaySamples = std::clamp<size_t> (samples, 64, bufL.size() - 4);
    }

    void process (float& ioL, float& ioR, float mix, float feedback = 0.40f) noexcept
    {
        if (bufL.empty()) return;
        const size_t sz = bufL.size();
        const size_t rIdx = (writePos + sz - delaySamples) % sz;
        const float dL = bufL[rIdx];
        const float dR = bufR[rIdx];

        const float monoIn = 0.5f * (ioL + ioR);
        hpL += 0.045f * (monoIn - hpL);
        const float hpfIn = monoIn - hpL;

        lpL += 0.35f * (dR - lpL);
        lpR += 0.35f * (dL - lpR);

        bufL[writePos] = std::tanh (hpfIn + lpL * feedback);
        bufR[writePos] = std::tanh (lpR * feedback);
        writePos = (writePos + 1) % sz;

        ioL += dL * mix;
        ioR += dR * mix;
    }
};

// Lightweight stereo Schroeder reverb (4 parallel damped combs + 2 series allpasses per side)
struct StereoReverb
{
    struct Comb
    {
        std::vector<float> buf;
        size_t idx = 0;
        float filt = 0.0f;
        float process (float x, float fb, float damp) noexcept
        {
            const float y = buf[idx];
            filt = y * (1.0f - damp) + filt * damp;
            buf[idx] = x + filt * fb;
            if (++idx >= buf.size()) idx = 0;
            return y;
        }
    };
    struct Allpass
    {
        std::vector<float> buf;
        size_t idx = 0;
        float process (float x) noexcept
        {
            const float b = buf[idx];
            const float y = -x + b;
            buf[idx] = x + b * 0.5f;
            if (++idx >= buf.size()) idx = 0;
            return y;
        }
    };

    std::array<Comb, 4> combL, combR;
    std::array<Allpass, 2> apL, apR;
    float hpL = 0.0f, hpR = 0.0f;
    float roomFb = 0.80f;
    float damp = 0.35f;

    void init (float size01 = 0.65f, float damp01 = 0.35f)
    {
        const int cL[4] = { 1116, 1188, 1277, 1356 };
        const int cR[4] = { 1139, 1211, 1300, 1379 };
        const int aL[2] = { 556, 441 };
        const int aR[2] = { 579, 464 };
        for (int i = 0; i < 4; ++i)
        {
            combL[i].buf.assign (static_cast<size_t> (cL[i] * (0.65f + size01 * 0.7f)), 0.0f);
            combR[i].buf.assign (static_cast<size_t> (cR[i] * (0.65f + size01 * 0.7f)), 0.0f);
            combL[i].idx = combR[i].idx = 0;
            combL[i].filt = combR[i].filt = 0.0f;
        }
        for (int i = 0; i < 2; ++i)
        {
            apL[i].buf.assign (static_cast<size_t> (aL[i]), 0.0f);
            apR[i].buf.assign (static_cast<size_t> (aR[i]), 0.0f);
            apL[i].idx = apR[i].idx = 0;
        }
        roomFb = clampf (0.68f + size01 * 0.24f, 0.55f, 0.93f);
        damp = clampf (damp01, 0.10f, 0.85f);
        hpL = hpR = 0.0f;
    }

    void process (float& ioL, float& ioR, float wetMix) noexcept
    {
        // HPF input to avoid muddy low-end buildup
        hpL += 0.035f * (ioL - hpL);
        hpR += 0.035f * (ioR - hpR);
        const float inL = (ioL - hpL) * 0.28f;
        const float inR = (ioR - hpR) * 0.28f;

        float oL = 0.0f, oR = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            oL += combL[i].process (inL, roomFb, damp);
            oR += combR[i].process (inR, roomFb, damp);
        }
        oL = apL[1].process (apL[0].process (oL));
        oR = apR[1].process (apR[0].process (oR));

        ioL += oL * wetMix;
        ioR += oR * wetMix;
    }
};

// Quarter-note club sidechain pump gain curve
inline float sidechainGain (double beatPhase01, float amount01) noexcept
{
    const float p = static_cast<float> (beatPhase01 - std::floor (beatPhase01));
    const float rec = (p < 0.05f) ? (1.0f - p / 0.05f) : std::pow (clampf ((p - 0.05f) / 0.95f, 0.0f, 1.0f), 1.55f);
    return clampf (1.0f - amount01 * 0.88f * (1.0f - rec), 0.08f, 1.0f);
}

// JP-8000 style 7-voice supersaw constants
inline constexpr std::array<float, 7> kSuperSawDetune = {
    -0.110f, -0.062f, -0.0195f, 0.0f, 0.0199f, 0.0628f, 0.107f
};
inline constexpr std::array<float, 7> kSuperSawPan = {
    -0.88f, -0.58f, -0.28f, 0.0f, 0.28f, 0.58f, 0.88f
};

// 10 club keys (MIDI root note around C3 = 48 for leads/chords, drop -12/-24 for bass)
struct ClubKey
{
    const char* name;
    int rootMidi; // octave 2/3 reference
    std::array<int, 7> minorIntervals; // Natural minor or Phrygian
};

inline constexpr std::array<ClubKey, 10> kClubKeys = {{
    { "Am",  45, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Cm",  48, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Dm",  50, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Em",  40, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Fm",  41, { 0, 1, 3, 5, 7, 8, 10 } }, // slight Phrygian flavor works awesome for Techno/House
    { "Gm",  43, { 0, 2, 3, 5, 7, 8, 10 } },
    { "F#m", 42, { 0, 2, 3, 5, 7, 8, 10 } },
    { "Bbm", 46, { 0, 2, 3, 5, 7, 8, 10 } },
    { "C#m", 49, { 0, 2, 3, 5, 7, 8, 10 } },
    { "G#m", 44, { 0, 2, 3, 5, 7, 8, 10 } }
}};

inline const char* noteNameOnly (int midi) noexcept
{
    static constexpr const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[((midi % 12) + 12) % 12];
}

} // namespace sf
