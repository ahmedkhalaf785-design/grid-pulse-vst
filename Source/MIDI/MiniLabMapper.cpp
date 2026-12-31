#include "MiniLabMapper.h"
#include "../Parameters.h"

MiniLabMapper::MiniLabMapper()
{
    resetToMiniLabDefaults();
}

void MiniLabMapper::resetToMiniLabDefaults()
{
    for (auto& slot : ccToParam)
        slot.store (-1, std::memory_order_relaxed);

    // Map BOTH Arturia/User Mode CCs and DAW Mode CCs to parameters 0..11
    for (int i = 0; i < GridPulseParams::kNumMiniLabControls; ++i)
    {
        const int artCC = GridPulseParams::kArturiaCCs[static_cast<size_t> (i)];
        const int dawCC = GridPulseParams::kDawCCs[static_cast<size_t> (i)];
        if (artCC >= 0 && artCC < 128)
            ccToParam[static_cast<size_t> (artCC)].store (i, std::memory_order_relaxed);
        if (dawCC >= 0 && dawCC < 128)
            ccToParam[static_cast<size_t> (dawCC)].store (i, std::memory_order_relaxed);
    }

    autoMapEnabled.store (true, std::memory_order_relaxed);
}

void MiniLabMapper::clearMappingsForParam (int paramIndex)
{
    if (paramIndex < 0)
        return;

    for (auto& slot : ccToParam)
    {
        int expected = paramIndex;
        slot.compare_exchange_strong (expected, -1, std::memory_order_relaxed);
    }
}

void MiniLabMapper::assignMapping (int ccNumber, int paramIndex)
{
    if (ccNumber < 0 || ccNumber >= 128 || paramIndex < 0 || paramIndex >= GridPulseParams::kNumParameters)
        return;

    ccToParam[static_cast<size_t> (ccNumber)].store (paramIndex, std::memory_order_relaxed);
}

void MiniLabMapper::startMidiLearn (int paramIndex)
{
    if (paramIndex >= 0 && paramIndex < GridPulseParams::kNumParameters)
        learningParamIndex.store (paramIndex, std::memory_order_relaxed);
}

void MiniLabMapper::cancelMidiLearn()
{
    learningParamIndex.store (-1, std::memory_order_relaxed);
}

int MiniLabMapper::getParamForCC (int ccNumber) const noexcept
{
    if (ccNumber < 0 || ccNumber >= 128)
        return -1;
    return ccToParam[static_cast<size_t> (ccNumber)].load (std::memory_order_relaxed);
}

bool MiniLabMapper::handleIncomingCC (int ccNumber, int ccValue, juce::AudioProcessorValueTreeState& apvts)
{
    if (ccNumber < 0 || ccNumber >= 128)
        return false;

    const juce::int64 nowMs = juce::Time::currentTimeMillis();

    // Check active MIDI Learn first (skip mod wheel CC 1 only when learning? Allow learning any CC except sustain 64)
    const int learnTarget = learningParamIndex.load (std::memory_order_relaxed);
    if (learnTarget >= 0 && learnTarget < GridPulseParams::kNumParameters)
    {
        ccToParam[static_cast<size_t> (ccNumber)].store (learnTarget, std::memory_order_relaxed);
        learningParamIndex.store (-1, std::memory_order_relaxed);
        lastCcNumber.store (ccNumber, std::memory_order_relaxed);
        lastMappedParam.store (learnTarget, std::memory_order_relaxed);
        lastCcActivityMs.store (nowMs, std::memory_order_relaxed);
        return true;
    }

    if (! autoMapEnabled.load (std::memory_order_relaxed))
        return false;

    const int paramIndex = ccToParam[static_cast<size_t> (ccNumber)].load (std::memory_order_relaxed);
    if (paramIndex < 0 || paramIndex >= GridPulseParams::kNumParameters)
        return false;

    auto* param = apvts.getParameter (GridPulseParams::kAllParamIDs[static_cast<size_t> (paramIndex)]);
    if (param == nullptr)
        return false;

    float newNormalized = param->getValue();
    if (relativeMode.load (std::memory_order_relaxed))
    {
        // Arturia Relative2 (offset binary 64-centered signed delta)
        const int delta = ccValue - 64;
        if (delta == 0)
            return true;
        newNormalized = juce::jlimit (0.0f, 1.0f, newNormalized + static_cast<float> (delta) * 0.0125f);
    }
    else
    {
        newNormalized = juce::jlimit (0.0f, 1.0f, static_cast<float> (ccValue) / 127.0f);
    }

    param->setValueNotifyingHost (newNormalized);

    lastCcNumber.store (ccNumber, std::memory_order_relaxed);
    lastMappedParam.store (paramIndex, std::memory_order_relaxed);
    lastCcActivityMs.store (nowMs, std::memory_order_relaxed);
    return true;
}

juce::String MiniLabMapper::getMappingDescription (int paramIndex) const
{
    if (paramIndex < 0 || paramIndex >= GridPulseParams::kNumParameters)
        return "Unassigned";

    juce::StringArray ccs;
    for (int cc = 0; cc < 128; ++cc)
    {
        if (ccToParam[static_cast<size_t> (cc)].load (std::memory_order_relaxed) == paramIndex)
            ccs.add ("CC " + juce::String (cc));
    }

    if (ccs.isEmpty())
        return "Unassigned";

    juce::String prefix;
    if (paramIndex < GridPulseParams::kNumMiniLabControls)
        prefix = juce::String (GridPulseParams::kMiniLabLabels[static_cast<size_t> (paramIndex)]) + " - ";

    return prefix + ccs.joinIntoString (" / ");
}

std::unique_ptr<juce::XmlElement> MiniLabMapper::saveToXml() const
{
    auto xml = std::make_unique<juce::XmlElement> ("MiniLabMappings");
    xml->setAttribute ("autoMap", autoMapEnabled.load (std::memory_order_relaxed));
    xml->setAttribute ("relativeMode", relativeMode.load (std::memory_order_relaxed));

    for (int cc = 0; cc < 128; ++cc)
    {
        const int target = ccToParam[static_cast<size_t> (cc)].load (std::memory_order_relaxed);
        if (target >= 0)
        {
            auto* entry = xml->createNewChildElement ("Map");
            entry->setAttribute ("cc", cc);
            entry->setAttribute ("param", target);
        }
    }
    return xml;
}

void MiniLabMapper::loadFromXml (const juce::XmlElement* xml)
{
    if (xml == nullptr || ! xml->hasTagName ("MiniLabMappings"))
        return;

    for (auto& slot : ccToParam)
        slot.store (-1, std::memory_order_relaxed);

    autoMapEnabled.store (xml->getBoolAttribute ("autoMap", true), std::memory_order_relaxed);
    relativeMode.store (xml->getBoolAttribute ("relativeMode", false), std::memory_order_relaxed);

    int loadedCount = 0;
    for (auto* child = xml->getFirstChildElement(); child != nullptr; child = child->getNextElement())
    {
        if (child->hasTagName ("Map"))
        {
            const int cc = child->getIntAttribute ("cc", -1);
            const int target = child->getIntAttribute ("param", -1);
            if (cc >= 0 && cc < 128 && target >= 0 && target < GridPulseParams::kNumParameters)
            {
                ccToParam[static_cast<size_t> (cc)].store (target, std::memory_order_relaxed);
                ++loadedCount;
            }
        }
    }

    if (loadedCount == 0 && autoMapEnabled.load (std::memory_order_relaxed))
        resetToMiniLabDefaults();
}
