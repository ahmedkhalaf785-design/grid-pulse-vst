#include "PluginProcessor.h"
#include "PluginEditor.h"

GridPulseAudioProcessor::GridPulseAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GridPulseState", GridPulseParams::createParameterLayout())
{
    pCutoff     = apvts.getRawParameterValue (GridPulseParams::cutoff);
    pResonance  = apvts.getRawParameterValue (GridPulseParams::resonance);
    pEnvAmt     = apvts.getRawParameterValue (GridPulseParams::envAmt);
    pDecay      = apvts.getRawParameterValue (GridPulseParams::decay);
    pShape      = apvts.getRawParameterValue (GridPulseParams::shape);
    pDetune     = apvts.getRawParameterValue (GridPulseParams::detune);
    pWarmth     = apvts.getRawParameterValue (GridPulseParams::warmth);
    pPump       = apvts.getRawParameterValue (GridPulseParams::pump);
    pSubLevel   = apvts.getRawParameterValue (GridPulseParams::subLevel);
    pReverbMix  = apvts.getRawParameterValue (GridPulseParams::reverbMix);
    pDelayMix   = apvts.getRawParameterValue (GridPulseParams::delayMix);
    pOutputGain = apvts.getRawParameterValue (GridPulseParams::outputGain);
    pEngineMode = apvts.getRawParameterValue (GridPulseParams::engineMode);
    pUnisonMode = apvts.getRawParameterValue (GridPulseParams::unisonMode);
    pGlide      = apvts.getRawParameterValue (GridPulseParams::glide);
    pPunch      = apvts.getRawParameterValue (GridPulseParams::punch);
    pLowGain    = apvts.getRawParameterValue (GridPulseParams::lowGain);
    pLowFreq    = apvts.getRawParameterValue (GridPulseParams::lowFreq);
    pHighGain   = apvts.getRawParameterValue (GridPulseParams::highGain);
    pHighFreq   = apvts.getRawParameterValue (GridPulseParams::highFreq);
    pAttack     = apvts.getRawParameterValue (GridPulseParams::attack);
    pRelease    = apvts.getRawParameterValue (GridPulseParams::release);
    pReverbMode = apvts.getRawParameterValue (GridPulseParams::reverbMode);
    pSpaceLoCut = apvts.getRawParameterValue (GridPulseParams::spaceLoCut);
    pWidth      = apvts.getRawParameterValue (GridPulseParams::width);
    pBypass     = apvts.getRawParameterValue (GridPulseParams::bypass);

    bypassParam = apvts.getParameter (GridPulseParams::bypass);

    // Initialize to Preset 0 (TRANCE · Uplifting Supersaw)
    loadFactoryPreset (0);
}

void GridPulseAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.prepare (sampleRate, samplesPerBlock);
    fxRack.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0);
}

void GridPulseAudioProcessor::releaseResources()
{
    synth.reset();
    fxRack.reset();
}

bool GridPulseAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

SynthParams GridPulseAudioProcessor::readSynthParams() const noexcept
{
    SynthParams sp;
    sp.engineMode = juce::jlimit (0, 2, juce::roundToInt (pEngineMode->load (std::memory_order_relaxed)));
    sp.unisonMode = juce::jlimit (0, 1, juce::roundToInt (pUnisonMode->load (std::memory_order_relaxed)));
    sp.shape      = pShape->load (std::memory_order_relaxed) * 0.01f;
    sp.detune     = pDetune->load (std::memory_order_relaxed) * 0.01f;
    sp.subLevel   = pSubLevel->load (std::memory_order_relaxed) * 0.01f;
    sp.glideMs    = pGlide->load (std::memory_order_relaxed);
    sp.cutoffHz   = pCutoff->load (std::memory_order_relaxed);
    sp.resonance  = pResonance->load (std::memory_order_relaxed) * 0.01f;
    sp.envAmt     = pEnvAmt->load (std::memory_order_relaxed) * 0.01f;
    sp.attackMs   = pAttack->load (std::memory_order_relaxed);
    sp.decayMs    = pDecay->load (std::memory_order_relaxed);
    sp.releaseMs  = pRelease->load (std::memory_order_relaxed);
    return sp;
}

FxParams GridPulseAudioProcessor::readFxParams() const noexcept
{
    FxParams fp;
    fp.punch        = pPunch->load (std::memory_order_relaxed) * 0.01f;
    fp.pump         = pPump->load (std::memory_order_relaxed) * 0.01f;
    fp.lowGainDb    = pLowGain->load (std::memory_order_relaxed);
    fp.lowFreqHz    = pLowFreq->load (std::memory_order_relaxed);
    fp.highGainDb   = pHighGain->load (std::memory_order_relaxed);
    fp.highFreqHz   = pHighFreq->load (std::memory_order_relaxed);
    fp.warmth       = pWarmth->load (std::memory_order_relaxed) * 0.01f;
    fp.reverbMix    = pReverbMix->load (std::memory_order_relaxed) * 0.01f;
    fp.reverbMode   = juce::jlimit (0, 2, juce::roundToInt (pReverbMode->load (std::memory_order_relaxed)));
    fp.delayMix     = pDelayMix->load (std::memory_order_relaxed) * 0.01f;
    fp.spaceLoCutHz = pSpaceLoCut->load (std::memory_order_relaxed);
    fp.width        = pWidth->load (std::memory_order_relaxed) * 0.01f;
    fp.outputGainDb = pOutputGain->load (std::memory_order_relaxed);
    return fp;
}

void GridPulseAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (buffer.getNumChannels() < 2 || numSamples <= 0)
        return;

    const bool isBypassed = (pBypass->load (std::memory_order_relaxed) >= 0.5f);

    // Still process MIDI Learn / CC mappings even if bypassed so user can tweak seamlessly
    if (isBypassed)
    {
        for (const auto metadata : midiMessages)
        {
            const auto msg = metadata.getMessage();
            if (msg.isController())
                miniLabMapper.handleIncomingCC (msg.getControllerNumber(), msg.getControllerValue(), apvts);
        }
        fxRack.reset();
        return;
    }

    // Pull host transport info for tempo-synced delay & sidechain pump
    double bpm = fallbackBpm;
    bool hostPlaying = false;
    double ppqPos = 0.0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
            {
                bpm = juce::jlimit (60.0, 200.0, *hostBpm);
                fallbackBpm = bpm;
            }
            hostPlaying = pos->getIsPlaying();
            if (auto hostPpq = pos->getPpqPosition())
                ppqPos = *hostPpq;
        }
    }

    auto sp = readSynthParams();
    const bool monoLegato = (sp.unisonMode == 0 && sp.glideMs > 1.0f);

    // Sample-accurate MIDI event slicing
    int currentSample = 0;

    for (const auto metadata : midiMessages)
    {
        const int eventPos = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (eventPos > currentSample)
        {
            synth.render (buffer, currentSample, eventPos - currentSample, sp);
            currentSample = eventPos;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            synth.handleNoteOn (msg.getNoteNumber(), msg.getFloatVelocity(), monoLegato);
        }
        else if (msg.isNoteOff())
        {
            synth.handleNoteOff (msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            synth.handleAllNotesOff();
        }
        else if (msg.isPitchWheel())
        {
            synth.setPitchBend (msg.getPitchWheelValue());
        }
        else if (msg.isController())
        {
            const int ccNum = msg.getControllerNumber();
            const int ccVal = msg.getControllerValue();
            if (ccNum == 1)
                synth.setModWheel (ccVal);
            else if (ccNum == 123 || ccNum == 120)
                synth.handleAllNotesOff();

            miniLabMapper.handleIncomingCC (ccNum, ccVal, apvts);
            sp = readSynthParams();
        }
    }

    if (currentSample < numSamples)
        synth.render (buffer, currentSample, numSamples - currentSample, sp);

    const auto fp = readFxParams();
    fxRack.process (buffer, fp, bpm, hostPlaying, ppqPos);
}

void GridPulseAudioProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String GridPulseAudioProcessor::getProgramName (int index)
{
    return PresetManager::getPreset (index).name;
}

void GridPulseAudioProcessor::loadFactoryPreset (int index)
{
    const int clamped = juce::jlimit (0, PresetManager::kNumPresets - 1, index);
    currentPresetIndex.store (clamped, std::memory_order_relaxed);
    PresetManager::applyPreset (apvts, clamped);
}

void GridPulseAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return;

    xml->setAttribute ("presetIndex", currentPresetIndex.load (std::memory_order_relaxed));

    // Replace existing MiniLabMappings child if present
    if (auto* oldMap = xml->getChildByName ("MiniLabMappings"))
        xml->removeChildElement (oldMap, true);
    xml->addChildElement (miniLabMapper.saveToXml().release());

    copyXmlToBinary (*xml, destData);
}

void GridPulseAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    currentPresetIndex.store (juce::jlimit (0, PresetManager::kNumPresets - 1,
                                            xml->getIntAttribute ("presetIndex", 0)),
                              std::memory_order_relaxed);

    if (auto* mapXml = xml->getChildByName ("MiniLabMappings"))
        miniLabMapper.loadFromXml (mapXml);

    // Strip custom child before loading ValueTree into APVTS
    if (auto* mapXml = xml->getChildByName ("MiniLabMappings"))
        xml->removeChildElement (mapXml, true);

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* GridPulseAudioProcessor::createEditor()
{
    return new GridPulseAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GridPulseAudioProcessor();
}
