// ============================================================================
// SAMVAD — MicrotonalAnalyzer (Phase 4: Exact Note Pipeline — Stage 3)
// Indian Brain overlay: processes transcribed notes + pitch contour
// through SwaraMapper and GamakaDetector for shruti-level analysis.
// ============================================================================
#pragma once

#include "samvad/transcription/AudioTranscriber.h"
#include "samvad/indian/GamakaDetector.h"
#include "samvad/common/MusicTypes.h"

#include <memory>
#include <string>
#include <vector>

namespace samvad::transcription
{

  // ========================================================================
  // Configuration
  // ========================================================================

  struct MicrotonalConfig
  {
    PitchClass tonic = PitchClass::C; ///< tonic for shruti mapping
    float tonicFrequency = 261.63f;   ///< Hz
    float gamakaMinDuration = 0.05f;  ///< minimum gamaka duration (sec)
    float pitchBendThreshold = 15.0f; ///< cents threshold for "significant" bend
    bool enableGamakaDetection = true;
    bool enableShrutiMapping = true;
    int maxRagaCandidates = 3;
  };

  // ========================================================================
  // Output structures
  // ========================================================================

  /// A single analyzed note with Indian music context.
  struct MicrotonalNote
  {
    // From transcription
    int pitchMidi;
    double startSec;
    double endSec;
    float velocity;

    // Indian Brain analysis
    Swara swara;
    std::string shrutiName; ///< e.g. "Ri1 (Shuddh Re)"
    float centsFromSa;      ///< distance from tonic in cents
    float pitchBendCents;   ///< deviation from 12-TET

    // Gamaka info
    GamakaType gamakaType = GamakaType::None;
    float gamakaIntensity = 0.0f;
  };

  /// Time-stamped raga shift.
  struct RagaShift
  {
    double startSec;
    double endSec;
    std::string ragaId;
    std::string ragaName;
    std::string thaat;
    float confidence;
  };

  /// Full microtonal analysis result.
  struct MicrotonalResult
  {
    std::vector<MicrotonalNote> notes;
    std::vector<GamakaEvent> gamakas;
    std::vector<RagaShift> ragaTimeline;

    /// Top raga for the whole piece.
    std::string topRagaId;
    std::string topRagaName;
    float topRagaConfidence = 0.0f;

    /// Unique swaras used in the piece.
    std::vector<Swara> uniqueSwaras;

    /// Error message (empty on success).
    std::string errorMessage;
    bool success() const { return errorMessage.empty(); }
  };

  // ========================================================================
  // MicrotonalAnalyzer
  // ========================================================================

  class MicrotonalAnalyzer
  {
  public:
    MicrotonalAnalyzer();
    ~MicrotonalAnalyzer();

    // Non-copyable
    MicrotonalAnalyzer(const MicrotonalAnalyzer &) = delete;
    MicrotonalAnalyzer &operator=(const MicrotonalAnalyzer &) = delete;
    MicrotonalAnalyzer(MicrotonalAnalyzer &&) noexcept;
    MicrotonalAnalyzer &operator=(MicrotonalAnalyzer &&) noexcept;

    /// Configure with tonic and detection parameters.
    void configure(const MicrotonalConfig &config);

    /// Analyze transcribed notes + pitch contour.
    [[nodiscard]] MicrotonalResult analyze(
        const std::vector<TranscribedNote> &notes,
        const std::vector<PitchContourPoint> &contour);

    /// Analyze transcribed notes only (no pitch contour).
    [[nodiscard]] MicrotonalResult analyze(
        const std::vector<TranscribedNote> &notes);

  private:
    MicrotonalConfig config_;

    class Impl;
    std::unique_ptr<Impl> pImpl_;

    /// Map a single transcribed note to microtonal context.
    MicrotonalNote mapNote(const TranscribedNote &note) const;

    /// Build NoteEvents from transcribed notes for RagaDetector.
    std::vector<NoteEvent> toNoteEvents(
        const std::vector<TranscribedNote> &notes) const;

    /// Build PitchBendEvents from pitch contour.
    std::vector<PitchBendEvent> toPitchBendEvents(
        const std::vector<PitchContourPoint> &contour) const;
  };

} // namespace samvad::transcription
