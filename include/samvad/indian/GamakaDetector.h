// ============================================================================
// SAMVAD — Gamaka Detector
// Detects ornamentations (gamakas) in melodic lines
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>

namespace samvad
{

    /// A detected gamaka event.
    struct GamakaEvent
    {
        GamakaType type;
        Swara baseSwara;
        Swara targetSwara;      // For kampita, jaru, etc.
        float intensity = 0.0f; // 0.0–1.0
        double startTime = 0.0;
        double duration = 0.0;
    };

    /// Detects gamakas (ornamentations) from pitch bend / velocity patterns.
    class GamakaDetector
    {
    public:
        GamakaDetector();
        ~GamakaDetector();

        /// Process a note event and detect any associated gamaka.
        void processNote(const NoteEvent &event);

        /// Get detected gamakas since last call to consume().
        [[nodiscard]] std::vector<GamakaEvent> consume();

        /// Check if a gamaka is currently active.
        [[nodiscard]] bool isActive() const;

        /// Reset state.
        void reset();

        /// Set sensitivity (0.0 = less sensitive, 1.0 = most sensitive).
        void setSensitivity(float sensitivity);

    private:
        float sensitivity_ = 0.5f;
        std::vector<GamakaEvent> pendingGamakas_;
        std::vector<NoteEvent> recentNotes_;
        static constexpr size_t kRecentNotesWindow = 16;
    };

} // namespace samvad
