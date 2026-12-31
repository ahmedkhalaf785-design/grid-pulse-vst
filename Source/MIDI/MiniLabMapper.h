#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class MiniLabMapper
{
public:
    MiniLabMapper();

    void resetToMiniLabDefaults();
    void clearMappingsForParam (int paramIndex);
    void assignMapping (int ccNumber, int paramIndex);

    void startMidiLearn (int paramIndex);
    void cancelMidiLearn();
    int getLearningParamIndex() const noexcept { return learningParamIndex.load (std::memory_order_relaxed); }

    void setAutoMapEnabled (bool enabled) noexcept { autoMapEnabled.store (enabled, std::memory_order_relaxed); }
    bool isAutoMapEnabled() const noexcept { return autoMapEnabled.load (std::memory_order_relaxed); }

    void setRelativeMode (bool relative) noexcept { relativeMode.store (relative, std::memory_order_relaxed); }
    bool isRelativeMode() const noexcept { return relativeMode.load (std::memory_order_relaxed); }

    // Handles a single MIDI CC message from processBlock (lock-free, real-time safe).
    // Returns true if the message was consumed by MIDI Learn or mapped to a parameter.
    bool handleIncomingCC (int ccNumber, int ccValue, juce::AudioProcessorValueTreeState& apvts);

    int getParamForCC (int ccNumber) const noexcept;
    juce::String getMappingDescription (int paramIndex) const;

    juce::int64 getLastCcActivityMs() const noexcept { return lastCcActivityMs.load (std::memory_order_relaxed); }
    int getLastCcNumber() const noexcept { return lastCcNumber.load (std::memory_order_relaxed); }
    int getLastMappedParam() const noexcept { return lastMappedParam.load (std::memory_order_relaxed); }

    std::unique_ptr<juce::XmlElement> saveToXml() const;
    void loadFromXml (const juce::XmlElement* xml);

private:
    std::array<std::atomic<int>, 128> ccToParam {};
    std::atomic<int> learningParamIndex { -1 };
    std::atomic<bool> autoMapEnabled { true };
    std::atomic<bool> relativeMode { false };

    std::atomic<juce::int64> lastCcActivityMs { 0 };
    std::atomic<int> lastCcNumber { -1 };
    std::atomic<int> lastMappedParam { -1 };
};
