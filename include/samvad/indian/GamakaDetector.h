// ============================================================================
// SAMVAD — Gamaka Detector (Phase 2)
// Classifies all 6 gamaka types from pitch-bend / note patterns
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <deque>
#include <optional>

namespace samvad
{

    struct GamakaEvent
    {
        GamakaType type = GamakaType::None;
        Swara baseSwara;
        Swara targetSwara;           // For jaru/meend
        float intensity = 0.0f;      // 0–1
        float deviationCents = 0.0f; // Current pitch deviation
        double startTime = 0.0;
        double duration = 0.0;
    };

    /// Pitch-bend event (from MIDI pitch wheel or continuous controller).
    struct PitchBendEvent
    {
        float centsFromBase = 0.0f; // −200 … +200 typically
        double timestamp = 0.0;
    };

    class GamakaDetector
    {
    public:
        GamakaDetector();
        ~GamakaDetector();

        // ---- Input ----------------------------------------------------------

        /// Process a note-on/off event.
        void processNote(const NoteEvent &event);

        /// Process a pitch-bend message (called from MIDI thread).
        void processPitchBend(const PitchBendEvent &bend);

        // ---- Output ---------------------------------------------------------

        /// Consume detected gamakas since last call.
        [[nodiscard]] std::vector<GamakaEvent> consume();

        /// Non-destructive peek at current gamakas.
        [[nodiscard]] const std::vector<GamakaEvent> &peek() const;

        [[nodiscard]] bool isActive() const;
        void reset();

        // ---- Configuration --------------------------------------------------
        void setSensitivity(float s);          // 0.0 – 1.0, default 0.5
        void setMinKampitaOscillations(int n); // default 2
        void setGlideThresholdCents(float c);  // default 50

    private:
        // ---- Detection algorithms -------------------------------------------
        [[nodiscard]] std::optional<GamakaEvent>
        detectKampita(const std::deque<PitchBendEvent> &bends,
                      Swara base) const; // oscillation

        [[nodiscard]] std::optional<GamakaEvent>
        detectAndolan(const std::deque<PitchBendEvent> &bends,
                      Swara base) const; // slow oscillation

        [[nodiscard]] std::optional<GamakaEvent>
        detectJaru(const std::deque<PitchBendEvent> &bends,
                   Swara from, Swara to) const; // slide

        [[nodiscard]] std::optional<GamakaEvent>
        detectMeend(const std::deque<PitchBendEvent> &bends,
                    Swara from, Swara to) const; // glide

        [[nodiscard]] std::optional<GamakaEvent>
        detectNokku(const NoteEvent &ev,
                    Swara base) const; // stressed touch

        [[nodiscard]] std::optional<GamakaEvent>
        detectKan(const std::deque<NoteEvent> &notes,
                  Swara base) const; // grace note

        float sensitivity_ = 0.5f;
        int minKampitaOscil_ = 2;
        float glideThresholdCents_ = 50.0f;

        std::deque<NoteEvent> recentNotes_;      // last 16 note events
        std::deque<PitchBendEvent> recentBends_; // last 64 bend events
        std::vector<GamakaEvent> pendingGamakas_;

        static constexpr size_t kMaxNotes = 16;
        static constexpr size_t kMaxBends = 64;
    };

} // namespace samvad
