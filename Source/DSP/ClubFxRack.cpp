#include "ClubFxRack.h"
#include <algorithm>
#include <cmath>

void ClubFxRack::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 44100.0;
    const int blockSz = std::max (1, maxBlockSize);

    juce::dsp::ProcessSpec monoSpec;
    monoSpec.sampleRate = sampleRate;
    monoSpec.maximumBlockSize = static_cast<juce::uint32> (blockSz);
    monoSpec.numChannels = 1;

    juce::dsp::ProcessSpec stereoSpec = monoSpec;
    stereoSpec.numChannels = 2;

    lowShelfL.prepare (monoSpec);
    lowShelfR.prepare (monoSpec);
    highShelfL.prepare (monoSpec);
    highShelfR.prepare (monoSpec);

    bassSplitL.prepare (monoSpec);
    bassSplitR.prepare (monoSpec);
    bassSplitL.setCutoffFrequency (140.0f);
    bassSplitR.setCutoffFrequency (140.0f);

    spaceHpfL.prepare (monoSpec);
    spaceHpfR.prepare (monoSpec);
    delayHpfL.prepare (monoSpec);
    delayHpfR.prepare (monoSpec);
    spaceHpfL.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    spaceHpfR.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    delayHpfL.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    delayHpfR.setType (juce::dsp::StateVariableTPTFilterType::highpass);

    reverb.prepare (stereoSpec);
    reverbScratch.setSize (2, blockSz, false, true, true);

    // Allocate up to 2.0 seconds of stereo delay buffer
    maxDelaySamples = static_cast<int> (sampleRate * 2.0) + 16;
    delayBufL.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    delayBufR.assign (static_cast<size_t> (maxDelaySamples), 0.0f);
    delayWriteIdx = 0;
    smoothedDelaySamples = static_cast<float> (sampleRate * 0.75 * 60.0 / 126.0);

    lastLowFreq = -1.0f;
    lastHighFreq = -1.0f;
    lastSpaceLoCut = -1.0f;
    lastReverbMode = -1;

    reset();
}

void ClubFxRack::reset()
{
    compEnv = 0.0f;
    prevSampleL = 0.0f;
    prevSampleR = 0.0f;
    pumpPhase = 0.0;
    limiterEnv = 1.0f;

    lowShelfL.reset();
    lowShelfR.reset();
    highShelfL.reset();
    highShelfR.reset();
    bassSplitL.reset();
    bassSplitR.reset();
    spaceHpfL.reset();
    spaceHpfR.reset();
    delayHpfL.reset();
    delayHpfR.reset();
    reverb.reset();

    std::fill (delayBufL.begin(), delayBufL.end(), 0.0f);
    std::fill (delayBufR.begin(), delayBufR.end(), 0.0f);
    delayWriteIdx = 0;

    prePeakL.store (0.0f, std::memory_order_relaxed);
    prePeakR.store (0.0f, std::memory_order_relaxed);
    postPeakL.store (0.0f, std::memory_order_relaxed);
    postPeakR.store (0.0f, std::memory_order_relaxed);
    punchGrDb.store (0.0f, std::memory_order_relaxed);
    pumpGrDb.store (0.0f, std::memory_order_relaxed);
    limitingActive.store (false, std::memory_order_relaxed);
}

void ClubFxRack::updateEqCoefficients (const FxParams& params)
{
    if (std::abs (params.lowFreqHz - lastLowFreq) > 0.25f || std::abs (params.lowGainDb - lastLowGain) > 0.05f)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            sampleRate,
            juce::jlimit (35.0f, 320.0f, params.lowFreqHz),
            0.707f,
            juce::Decibels::decibelsToGain (params.lowGainDb));
        *lowShelfL.coefficients = *coeffs;
        *lowShelfR.coefficients = *coeffs;
        lastLowFreq = params.lowFreqHz;
        lastLowGain = params.lowGainDb;
    }

    if (std::abs (params.highFreqHz - lastHighFreq) > 1.0f || std::abs (params.highGainDb - lastHighGain) > 0.05f)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            sampleRate,
            juce::jlimit (1500.0f, static_cast<float> (sampleRate * 0.44), params.highFreqHz),
            0.707f,
            juce::Decibels::decibelsToGain (params.highGainDb));
        *highShelfL.coefficients = *coeffs;
        *highShelfR.coefficients = *coeffs;
        lastHighFreq = params.highFreqHz;
        lastHighGain = params.highGainDb;
    }
}

void ClubFxRack::updateSpaceFilters (const FxParams& params)
{
    if (std::abs (params.spaceLoCutHz - lastSpaceLoCut) > 0.5f)
    {
        const float cut = juce::jlimit (60.0f, 1600.0f, params.spaceLoCutHz);
        spaceHpfL.setCutoffFrequency (cut);
        spaceHpfR.setCutoffFrequency (cut);
        delayHpfL.setCutoffFrequency (cut);
        delayHpfR.setCutoffFrequency (cut);
        lastSpaceLoCut = params.spaceLoCutHz;
    }

    if (params.reverbMode != lastReverbMode)
    {
        if (params.reverbMode == 0) // CLUB tight room
        {
            reverbParams.roomSize = 0.42f;
            reverbParams.damping = 0.55f;
            reverbParams.width = 0.85f;
        }
        else if (params.reverbMode == 1) // PLATE dense studio plate
        {
            reverbParams.roomSize = 0.68f;
            reverbParams.damping = 0.30f;
            reverbParams.width = 1.0f;
        }
        else // HALL massive uplifting Trance hall
        {
            reverbParams.roomSize = 0.90f;
            reverbParams.damping = 0.22f;
            reverbParams.width = 1.0f;
        }
        reverbParams.wetLevel = 1.0f;
        reverbParams.dryLevel = 0.0f;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);
        lastReverbMode = params.reverbMode;
    }
}

void ClubFxRack::process (juce::AudioBuffer<float>& buffer,
                          const FxParams& params,
                          double bpm,
                          bool hostPlaying,
                          double ppqPosition)
{
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0 || buffer.getNumChannels() < 2)
        return;

    const float sr = static_cast<float> (sampleRate);
    const double safeBpm = juce::jlimit (60.0, 200.0, bpm);
    currentBpm.store (static_cast<float> (safeBpm), std::memory_order_relaxed);

    updateEqCoefficients (params);
    updateSpaceFilters (params);

    float* chL = buffer.getWritePointer (0);
    float* chR = buffer.getWritePointer (1);

    // Ensure scratch buffer covers current block without allocating in steady state
    if (reverbScratch.getNumSamples() < numSamples)
        reverbScratch.setSize (2, numSamples, false, true, true);

    float blockPreL = 0.0f, blockPreR = 0.0f;
    float blockPostL = 0.0f, blockPostR = 0.0f;
    float maxPunchGrDb = 0.0f;
    float maxPumpGrDb = 0.0f;
    bool hitLimiter = false;

    // Punch compressor ballistics
    const float compAtk = std::exp (-1.0f / (0.0045f * sr));
    const float compRel = std::exp (-1.0f / (0.085f * sr));
    const float compThresh = juce::jmap (params.punch, 0.90f, 0.22f);
    const float compRatio = 1.0f + params.punch * 5.0f;
    const float makeupGain = 1.0f + params.punch * 0.42f;

    // Warmth analog saturation parameters
    const float drive = 1.0f + params.warmth * 2.65f;
    const float warmthComp = 1.0f / std::tanh (drive * 0.85f + 0.15f);

    // Tempo-synced dotted-1/8th ping-pong delay target
    const float targetDelaySamples = juce::jlimit (
        64.0f,
        static_cast<float> (maxDelaySamples - 4),
        static_cast<float> (sampleRate * 0.75 * 60.0 / safeBpm));
    const float delayFeedback = 0.42f;

    // Quarter-note phase tracking
    const double beatsPerSample = safeBpm / (60.0 * sampleRate);
    double localPhase = hostPlaying ? (ppqPosition - std::floor (ppqPosition)) : pumpPhase;
    if (localPhase < 0.0)
        localPhase += 1.0;

    // Limiter constants (-0.3 dBFS ceiling)
    const float limitCeil = 0.966f;
    const float limitRel = std::exp (-1.0f / (0.065f * sr));

    // Pre-pass: Pre-FX metering, Punch, Pump, Tone EQ, Warmth, copy wet feed for reverb
    float* revL = reverbScratch.getWritePointer (0);
    float* revR = reverbScratch.getWritePointer (1);

    for (int s = 0; s < numSamples; ++s)
    {
        float xL = chL[s];
        float xR = chR[s];

        blockPreL = std::max (blockPreL, std::abs (xL));
        blockPreR = std::max (blockPreR, std::abs (xR));

        // 1. PUNCH (transient emphasis + fast club compressor)
        if (params.punch > 0.005f)
        {
            const float diffL = xL - prevSampleL;
            const float diffR = xR - prevSampleR;
            prevSampleL = xL;
            prevSampleR = xR;

            xL += diffL * params.punch * 0.32f;
            xR += diffR * params.punch * 0.32f;

            const float det = std::max (std::abs (xL), std::abs (xR));
            if (det > compEnv)
                compEnv = compAtk * compEnv + (1.0f - compAtk) * det;
            else
                compEnv = compRel * compEnv + (1.0f - compRel) * det;

            float grGain = 1.0f;
            if (compEnv > compThresh)
            {
                const float over = compEnv / compThresh;
                grGain = std::pow (over, -(1.0f - 1.0f / compRatio));
                const float grDb = -juce::Decibels::gainToDecibels (std::max (0.05f, grGain));
                maxPunchGrDb = std::max (maxPunchGrDb, grDb);
            }

            xL *= grGain * makeupGain;
            xR *= grGain * makeupGain;
        }
        else
        {
            prevSampleL = xL;
            prevSampleR = xR;
        }

        // 2. PUMP (tempo-synced quarter-note club sidechain ducker)
        if (params.pump > 0.005f)
        {
            const float p = static_cast<float> (localPhase);
            // Smooth fast duck down right on the beat, curved club recovery
            const float curve = (p < 0.04f)
                ? (1.0f - p / 0.04f)
                : std::pow (juce::jlimit (0.0f, 1.0f, (p - 0.04f) / 0.96f), 1.65f);
            const float duckGain = juce::jlimit (0.06f, 1.0f, 1.0f - params.pump * 0.88f * (1.0f - curve));
            const float pumpDb = -juce::Decibels::gainToDecibels (duckGain);
            maxPumpGrDb = std::max (maxPumpGrDb, pumpDb);
            xL *= duckGain;
            xR *= duckGain;
        }

        localPhase += beatsPerSample;
        if (localPhase >= 1.0)
            localPhase -= 1.0;

        // 3. TONE EQ (stereo Low Shelf + High Shelf)
        xL = lowShelfL.processSample (xL);
        xR = lowShelfR.processSample (xR);
        xL = highShelfL.processSample (xL);
        xR = highShelfR.processSample (xR);

        // 4. WARMTH (asymmetric soft tube/tape saturator with auto-gain)
        if (params.warmth > 0.005f)
        {
            const float bias = params.warmth * 0.09f;
            const float wL = (std::tanh ((xL + bias) * drive) - std::tanh (bias * drive)) * warmthComp;
            const float wR = (std::tanh ((xR + bias) * drive) - std::tanh (bias * drive)) * warmthComp;
            xL = xL + (wL - xL) * params.warmth;
            xR = xR + (wR - xR) * params.warmth;
        }

        chL[s] = xL;
        chR[s] = xR;

        // Feed HPF-filtered signal into reverb scratch buffer
        revL[s] = spaceHpfL.processSample (0, xL);
        revR[s] = spaceHpfR.processSample (0, xR);
    }

    pumpPhase = localPhase;

    // 5. REVERB block processing
    if (params.reverbMix > 0.005f)
    {
        juce::dsp::AudioBlock<float> revBlock (reverbScratch.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> revCtx (revBlock);
        reverb.process (revCtx);
    }

    // 6. PING-PONG DELAY + REVERB MIX + STEREO WIDTH (mono bass below 140 Hz) + OUTPUT LIMITER
    const float outGain = juce::Decibels::decibelsToGain (params.outputGainDb);
    const float widthScale = juce::jlimit (0.0f, 2.0f, params.width);

    for (int s = 0; s < numSamples; ++s)
    {
        float xL = chL[s];
        float xR = chR[s];

        // Smooth delay time changes to avoid zipper noise
        smoothedDelaySamples += (targetDelaySamples - smoothedDelaySamples) * 0.0015f;
        float readPos = static_cast<float> (delayWriteIdx) - smoothedDelaySamples;
        if (readPos < 0.0f)
            readPos += static_cast<float> (maxDelaySamples);

        const int idxA = static_cast<int> (readPos) % maxDelaySamples;
        const int idxB = (idxA + 1) % maxDelaySamples;
        const float frac = readPos - std::floor (readPos);

        const float dL = delayBufL[static_cast<size_t> (idxA)] * (1.0f - frac) + delayBufL[static_cast<size_t> (idxB)] * frac;
        const float dR = delayBufR[static_cast<size_t> (idxA)] * (1.0f - frac) + delayBufR[static_cast<size_t> (idxB)] * frac;

        const float filtInL = delayHpfL.processSample (0, xL);
        const float filtInR = delayHpfR.processSample (0, xR);
        const float monoFeed = 0.5f * (filtInL + filtInR);

        // Ping-pong feedback cross-couple
        delayBufL[static_cast<size_t> (delayWriteIdx)] = std::tanh (monoFeed + dR * delayFeedback);
        delayBufR[static_cast<size_t> (delayWriteIdx)] = std::tanh (dL * delayFeedback);

        delayWriteIdx = (delayWriteIdx + 1) % maxDelaySamples;

        xL += dL * params.delayMix * 0.65f;
        xR += dR * params.delayMix * 0.65f;

        if (params.reverbMix > 0.005f)
        {
            xL += revL[s] * params.reverbMix * 0.72f;
            xR += revR[s] * params.reverbMix * 0.72f;
        }

        // Stereo width preserving mono low-end (<140 Hz)
        float lowL = 0.0f, highL = 0.0f, lowR = 0.0f, highR = 0.0f;
        bassSplitL.processSample (0, xL, lowL, highL);
        bassSplitR.processSample (0, xR, lowR, highR);

        const float bassMono = 0.5f * (lowL + lowR);
        const float mid = 0.5f * (highL + highR);
        const float side = 0.5f * (highL - highR) * widthScale;

        xL = (bassMono + mid + side) * outGain;
        xR = (bassMono + mid - side) * outGain;

        // Output brickwall safety limiter (-0.3 dBFS)
        const float peak = std::max (std::abs (xL), std::abs (xR));
        if (peak > limitCeil)
        {
            const float needed = limitCeil / peak;
            if (needed < limiterEnv)
                limiterEnv = needed;
            hitLimiter = true;
        }
        else
        {
            limiterEnv = limitRel * limiterEnv + (1.0f - limitRel) * 1.0f;
        }

        xL = juce::jlimit (-limitCeil, limitCeil, xL * limiterEnv);
        xR = juce::jlimit (-limitCeil, limitCeil, xR * limiterEnv);

        // NaN/Inf safeguard
        if (! std::isfinite (xL)) xL = 0.0f;
        if (! std::isfinite (xR)) xR = 0.0f;

        chL[s] = xL;
        chR[s] = xR;

        blockPostL = std::max (blockPostL, std::abs (xL));
        blockPostR = std::max (blockPostR, std::abs (xR));
    }

    // Smooth UI meter decay
    prePeakL.store (std::max (blockPreL, prePeakL.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);
    prePeakR.store (std::max (blockPreR, prePeakR.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);
    postPeakL.store (std::max (blockPostL, postPeakL.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);
    postPeakR.store (std::max (blockPostR, postPeakR.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);

    punchGrDb.store (std::max (maxPunchGrDb, punchGrDb.load (std::memory_order_relaxed) * 0.82f), std::memory_order_relaxed);
    pumpGrDb.store (std::max (maxPumpGrDb, pumpGrDb.load (std::memory_order_relaxed) * 0.78f), std::memory_order_relaxed);
    limitingActive.store (hitLimiter || limiterEnv < 0.96f, std::memory_order_relaxed);
}
