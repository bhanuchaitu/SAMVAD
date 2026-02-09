// ============================================================================
// SAMVAD — StateManager.cpp
// Application state management using JUCE ValueTree
// ============================================================================
#include "samvad/core/StateManager.h"

namespace samvad
{

    // ValueTree property identifiers
    namespace IDs
    {
        static const juce::Identifier SAMVAD_STATE{"SamvadState"};
        static const juce::Identifier handSplitPoint{"handSplitPoint"};
        static const juce::Identifier tonicNote{"tonicNote"};
        static const juce::Identifier referenceFrequency{"referenceFrequency"};
        static const juce::Identifier confidenceThreshold{"confidenceThreshold"};
        static const juce::Identifier westernBrainEnabled{"westernBrainEnabled"};
        static const juce::Identifier indianBrainEnabled{"indianBrainEnabled"};
    }

    StateManager::StateManager()
        : state_(IDs::SAMVAD_STATE)
    {
        // Set defaults
        state_.setProperty(IDs::handSplitPoint, static_cast<int>(MIDDLE_C), nullptr);
        state_.setProperty(IDs::tonicNote, 0, nullptr); // C
        state_.setProperty(IDs::referenceFrequency, DEFAULT_A4_FREQ, nullptr);
        state_.setProperty(IDs::confidenceThreshold, 0.3f, nullptr);
        state_.setProperty(IDs::westernBrainEnabled, true, nullptr);
        state_.setProperty(IDs::indianBrainEnabled, true, nullptr);
    }

    uint8_t StateManager::getHandSplitPoint() const
    {
        return static_cast<uint8_t>(static_cast<int>(state_.getProperty(IDs::handSplitPoint)));
    }

    PitchClass StateManager::getTonicNote() const
    {
        return static_cast<PitchClass>(static_cast<int>(state_.getProperty(IDs::tonicNote)));
    }

    double StateManager::getReferenceFrequency() const
    {
        return static_cast<double>(state_.getProperty(IDs::referenceFrequency));
    }

    float StateManager::getConfidenceThreshold() const
    {
        return static_cast<float>(state_.getProperty(IDs::confidenceThreshold));
    }

    bool StateManager::isWesternBrainEnabled() const
    {
        return static_cast<bool>(state_.getProperty(IDs::westernBrainEnabled));
    }

    bool StateManager::isIndianBrainEnabled() const
    {
        return static_cast<bool>(state_.getProperty(IDs::indianBrainEnabled));
    }

    void StateManager::setHandSplitPoint(uint8_t note)
    {
        state_.setProperty(IDs::handSplitPoint, static_cast<int>(note), nullptr);
    }

    void StateManager::setTonicNote(PitchClass tonic)
    {
        state_.setProperty(IDs::tonicNote, static_cast<int>(tonic), nullptr);
    }

    void StateManager::setReferenceFrequency(double freqHz)
    {
        state_.setProperty(IDs::referenceFrequency, freqHz, nullptr);
    }

    void StateManager::setConfidenceThreshold(float threshold)
    {
        state_.setProperty(IDs::confidenceThreshold, threshold, nullptr);
    }

    void StateManager::setWesternBrainEnabled(bool enabled)
    {
        state_.setProperty(IDs::westernBrainEnabled, enabled, nullptr);
    }

    void StateManager::setIndianBrainEnabled(bool enabled)
    {
        state_.setProperty(IDs::indianBrainEnabled, enabled, nullptr);
    }

    juce::ValueTree &StateManager::getState()
    {
        return state_;
    }

    const juce::ValueTree &StateManager::getState() const
    {
        return state_;
    }

} // namespace samvad
