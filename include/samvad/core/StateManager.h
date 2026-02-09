// ============================================================================
// SAMVAD — State Manager
// Application state management using JUCE ValueTree
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <juce_data_structures/juce_data_structures.h>
#include <string>

namespace samvad
{

    /// Manages global application state using JUCE ValueTree.
    /// Thread-safe reads; writes should go through dedicated methods.
    class StateManager
    {
    public:
        StateManager();

        // --- Getters ---
        [[nodiscard]] uint8_t getHandSplitPoint() const;
        [[nodiscard]] PitchClass getTonicNote() const;
        [[nodiscard]] double getReferenceFrequency() const;
        [[nodiscard]] float getConfidenceThreshold() const;
        [[nodiscard]] bool isWesternBrainEnabled() const;
        [[nodiscard]] bool isIndianBrainEnabled() const;

        // --- Setters ---
        void setHandSplitPoint(uint8_t note);
        void setTonicNote(PitchClass tonic);
        void setReferenceFrequency(double freqHz);
        void setConfidenceThreshold(float threshold);
        void setWesternBrainEnabled(bool enabled);
        void setIndianBrainEnabled(bool enabled);

        /// Get the underlying ValueTree (for JUCE component binding).
        juce::ValueTree &getState();
        const juce::ValueTree &getState() const;

    private:
        juce::ValueTree state_;
    };

} // namespace samvad
