#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace sf
{
inline constexpr double kSampleRate = 44100.0;
inline constexpr float  kSampleRateF = 44100.0f;
inline constexpr float  kPi = 3.14159265358979323846f;
inline constexpr float  kTwoPi = 6.28318530717958647692f;

struct StereoBuffer
{
    std::vector<float> L;
    std::vector<float> R;

    StereoBuffer() = default;
    explicit StereoBuffer (size_t n) : L (n, 0.0f), R (n, 0.0f) {}

    size_t size() const noexcept { return L.size(); }
    void clear() noexcept
    {
        std::fill (L.begin(), L.end(), 0.0f);
        std::fill (R.begin(), R.end(), 0.0f);
    }
    void resize (size_t n)
    {
        L.assign (n, 0.0f);
        R.assign (n, 0.0f);
    }
};

struct MasterStats
{
    float rmsDb = -100.0f;
    float peakDb = -100.0f;
    float durationSec = 0.0f;
    bool ok = false;
};

inline float clampf (float x, float lo, float hi) noexcept
{
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

inline float gainToDb (float g) noexcept
{
    return 20.0f * std::log10 (std::max (g, 1.0e-7f));
}

// One-pole DC blocker + 140 Hz mono-bass crossover + gentle soft-knee limiter (-0.5 dBFS ceiling)
// Ensures every sample is clean, punchy, phase-tight in the sub, and non-clipping.
inline MasterStats masterAndWriteWav (const std::filesystem::path& outPath,
                                      StereoBuffer& buf,
                                      bool isOneShot,
                                      float targetPeakDb = -0.7f,
                                      bool applyFadeInOut = true)
{
    MasterStats stats;
    const size_t n = buf.size();
    if (n == 0)
        return stats;

    // 1. Clean NaN/Inf + DC blocker (~18 Hz HPF)
    float prevXL = 0.0f, prevYL = 0.0f;
    float prevXR = 0.0f, prevYR = 0.0f;
    const float dcR = 0.9974f;
    for (size_t i = 0; i < n; ++i)
    {
        float xL = std::isfinite (buf.L[i]) ? buf.L[i] : 0.0f;
        float xR = std::isfinite (buf.R[i]) ? buf.R[i] : 0.0f;
        float yL = xL - prevXL + dcR * prevYL;
        float yR = xR - prevXR + dcR * prevYR;
        prevXL = xL; prevYL = yL;
        prevXR = xR; prevYR = yR;
        buf.L[i] = yL;
        buf.R[i] = yR;
    }

    // 2. Mono bass below 140 Hz (1-pole LP/HP split keeps phase clean & tight on club systems)
    const float lpAlpha = 1.0f - std::exp (-kTwoPi * 140.0f / kSampleRateF);
    float lpL = 0.0f, lpR = 0.0f;
    for (size_t i = 0; i < n; ++i)
    {
        lpL += lpAlpha * (buf.L[i] - lpL);
        lpR += lpAlpha * (buf.R[i] - lpR);
        const float hiL = buf.L[i] - lpL;
        const float hiR = buf.R[i] - lpR;
        const float monoLow = 0.5f * (lpL + lpR);
        buf.L[i] = monoLow + hiL;
        buf.R[i] = monoLow + hiR;
    }

    // 3. Peak normalization & gentle soft-clip if crest factor is huge so RMS is always healthy
    float peak = 0.0f;
    double sumSq = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const float aL = std::abs (buf.L[i]);
        const float aR = std::abs (buf.R[i]);
        peak = std::max (peak, std::max (aL, aR));
        sumSq += static_cast<double> (buf.L[i]) * buf.L[i] + static_cast<double> (buf.R[i]) * buf.R[i];
    }

    const float ceiling = dbToGain (-0.5f); // ~0.944
    const float targetPeak = dbToGain (targetPeakDb);

    if (peak > 1.0e-6f)
    {
        const float preRms = static_cast<float> (std::sqrt (sumSq / static_cast<double> (n * 2)));
        float scale = targetPeak / peak;

        // If a percussive/transient sample has very low RMS after peak norm, apply gentle saturation boost
        const float normRms = preRms * scale;
        float drive = 1.0f;
        if (normRms < 0.045f)
            drive = clampf (0.065f / std::max (normRms, 0.002f), 1.0f, 3.8f);

        float postPeak = 0.0f;
        for (size_t i = 0; i < n; ++i)
        {
            float sL = buf.L[i] * scale;
            float sR = buf.R[i] * scale;
            if (drive > 1.01f)
            {
                sL = std::tanh (sL * drive) / std::tanh (drive);
                sR = std::tanh (sR * drive) / std::tanh (drive);
            }
            buf.L[i] = sL;
            buf.R[i] = sR;
            postPeak = std::max (postPeak, std::max (std::abs (sL), std::abs (sR)));
        }

        if (postPeak > 1.0e-6f)
        {
            const float finalScale = std::min (ceiling, targetPeak) / postPeak;
            for (size_t i = 0; i < n; ++i)
            {
                buf.L[i] *= finalScale;
                buf.R[i] *= finalScale;
            }
        }
    }

    // 4. Micro-fades for click-free loop boundaries / clean one-shot endings
    if (applyFadeInOut)
    {
        const size_t fadeIn = std::min (n / 16, static_cast<size_t> (isOneShot ? 24 : 44));
        const size_t fadeOut = std::min (n / 8, static_cast<size_t> (isOneShot ? 220 : 64));
        for (size_t i = 0; i < fadeIn; ++i)
        {
            const float w = static_cast<float> (i) / static_cast<float> (std::max<size_t> (1, fadeIn));
            buf.L[i] *= w;
            buf.R[i] *= w;
        }
        for (size_t i = 0; i < fadeOut; ++i)
        {
            const size_t idx = n - 1 - i;
            const float w = static_cast<float> (i) / static_cast<float> (std::max<size_t> (1, fadeOut));
            buf.L[idx] *= w;
            buf.R[idx] *= w;
        }
    }

    // 5. Final exact DC removal & stats computation
    double meanL = 0.0, meanR = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        meanL += buf.L[i];
        meanR += buf.R[i];
    }
    meanL /= static_cast<double> (n);
    meanR /= static_cast<double> (n);

    float finalPeak = 0.0f;
    double finalSumSq = 0.0;
    std::vector<int16_t> pcm (n * 2);
    for (size_t i = 0; i < n; ++i)
    {
        const float sL = clampf (static_cast<float> (buf.L[i] - meanL), -0.985f, 0.985f);
        const float sR = clampf (static_cast<float> (buf.R[i] - meanR), -0.985f, 0.985f);
        finalPeak = std::max (finalPeak, std::max (std::abs (sL), std::abs (sR)));
        finalSumSq += static_cast<double> (sL) * sL + static_cast<double> (sR) * sR;
        pcm[i * 2]     = static_cast<int16_t> (std::lrint (sL * 32767.0f));
        pcm[i * 2 + 1] = static_cast<int16_t> (std::lrint (sR * 32767.0f));
    }

    // 6. Write standard RIFF/WAVE PCM 16-bit stereo 44.1 kHz
    std::filesystem::create_directories (outPath.parent_path());
    std::ofstream out (outPath, std::ios::binary);
    if (! out)
        return stats;

    const uint32_t numChannels = 2;
    const uint32_t sampleRate = 44100;
    const uint16_t bitsPerSample = 16;
    const uint16_t blockAlign = static_cast<uint16_t> (numChannels * (bitsPerSample / 8));
    const uint32_t byteRate = sampleRate * blockAlign;
    const uint32_t dataSize = static_cast<uint32_t> (pcm.size() * sizeof (int16_t));
    const uint32_t riffSize = 36 + dataSize;
    const uint32_t fmtSize = 16;
    const uint16_t audioFmt = 1; // PCM

    out.write ("RIFF", 4);
    out.write (reinterpret_cast<const char*> (&riffSize), 4);
    out.write ("WAVE", 4);
    out.write ("fmt ", 4);
    out.write (reinterpret_cast<const char*> (&fmtSize), 4);
    out.write (reinterpret_cast<const char*> (&audioFmt), 2);
    out.write (reinterpret_cast<const char*> (&numChannels), 2);
    out.write (reinterpret_cast<const char*> (&sampleRate), 4);
    out.write (reinterpret_cast<const char*> (&byteRate), 4);
    out.write (reinterpret_cast<const char*> (&blockAlign), 2);
    out.write (reinterpret_cast<const char*> (&bitsPerSample), 2);
    out.write ("data", 4);
    out.write (reinterpret_cast<const char*> (&dataSize), 4);
    out.write (reinterpret_cast<const char*> (pcm.data()), dataSize);
    out.close();

    const float rms = static_cast<float> (std::sqrt (finalSumSq / static_cast<double> (n * 2)));
    stats.rmsDb = gainToDb (rms);
    stats.peakDb = gainToDb (finalPeak);
    stats.durationSec = static_cast<float> (n) / kSampleRateF;
    stats.ok = out.good();
    return stats;
}

} // namespace sf
