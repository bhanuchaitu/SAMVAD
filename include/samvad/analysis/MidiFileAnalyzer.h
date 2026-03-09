// ============================================================================
// MidiFileAnalyzer.h — SAMVAD Phase 3.1
// Global-to-local MIDI file analysis pipeline.
// Loads .mid files, extracts tempo/beat/note data, and produces timed
// chord + raga timelines using the existing detection engines.
// ============================================================================
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "samvad/common/MusicTypes.h"

namespace samvad::analysis
{

  // ============================================================================
  // Data structures
  // ============================================================================

  /// A single note extracted from a MIDI file, fully time-coded in seconds.
  struct MidiNote
  {
    int pitchMidi;      ///< 0–127
    double startSec;    ///< onset time from file start (seconds)
    double durationSec; ///< sustained length (seconds)
    int velocity;       ///< 0–127
    int channel;        ///< 0-based MIDI channel
    int track;          ///< 0-based track index
  };

  /// Tempo change event (embedded MIDI meta event or computed).
  struct TempoEvent
  {
    double timeSec; ///< time this tempo takes effect
    double bpm;     ///< beats per minute
  };

  /// Time-signature meta event.
  struct TimeSignatureEvent
  {
    double timeSec;
    int numerator;
    int denominator;
  };

  /// A single beat position in the musical grid.
  struct BeatMarker
  {
    double timeSec;
    int beatIndexInBar; ///< 0-based (0 = downbeat)
    int barIndex;       ///< 0-based measure number
  };

  /// Chord detection result pinned to a time window.
  struct TimedChordResult
  {
    double startSec = 0.0;
    double endSec = 0.0;
    Chord chord;
    float confidence = 0.0f;
  };

  /// Raga detection result pinned to a time window.
  struct TimedRagaResult
  {
    double startSec;
    double endSec;
    RagaDetectionResult raga;
    float confidence;
  };

  // ============================================================================
  // MidiAnalysisResult
  // ============================================================================

  struct MidiAnalysisResult
  {
    std::string filePath;
    std::string errorMessage; ///< non-empty if analysis failed

    double durationSec = 0.0;
    int trackCount = 0;
    int noteCount = 0;
    double avgBpm = 120.0;

    std::vector<TempoEvent> tempoMap;
    std::vector<TimeSignatureEvent> timeSignatures;
    std::vector<BeatMarker> beats;
    std::vector<MidiNote> notes;

    std::vector<TimedChordResult> chordTimeline;
    std::vector<TimedRagaResult> ragaTimeline;

    // Global key detection via Krumhansl-Schmuckler (KeyDetector)
    int estimatedKeyRoot = 0; ///< 0=C … 11=B
    bool estimatedMinor = false;
    std::string estimatedKeyName; ///< e.g. "G major"

    bool success() const { return errorMessage.empty(); }
  };

  // ============================================================================
  // MidiFileAnalyzer
  // ============================================================================

  class MidiFileAnalyzer
  {
  public:
    MidiFileAnalyzer();
    ~MidiFileAnalyzer() = default;

    /// Load and fully analyze a .mid / .midi file.
    /// Returns a populated result; check result.success() for errors.
    MidiAnalysisResult analyze(const std::string &filePath);

    // -----------------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------------

    /// Width of sliding window used for chord detection (default 0.5 s).
    void setChordWindowSec(double sec) { chordWindowSec_ = sec; }

    /// Width of sliding window used for raga phrase analysis (default 2.0 s).
    void setRagaWindowSec(double sec) { ragaWindowSec_ = sec; }

    /// Tonic MIDI note for raga detection; 60 = C4 (default).
    void setTonic(int midiNote) { tonicMidi_ = midiNote; }

    /// Filter out notes shorter than this duration (default 0.05 s).
    void setMinNoteDurationSec(double s) { minNoteDurSec_ = s; }

    // -----------------------------------------------------------------------
    // Progress reporting
    // -----------------------------------------------------------------------

    /// Callback called at key stages with (progressFraction 0–1, stageName).
    using ProgressCallback = std::function<void(float, const std::string &)>;
    void setProgressCallback(ProgressCallback cb);

  private:
    double chordWindowSec_ = 0.5;
    double ragaWindowSec_ = 2.0;
    int tonicMidi_ = 60;
    double minNoteDurSec_ = 0.05;
    ProgressCallback progressCb_;

    void reportProgress(float p, const std::string &stage) const;

    /// Chord timeline: sliding windows across the note list.
    std::vector<TimedChordResult> buildChordTimeline(
        const std::vector<MidiNote> &notes,
        double durationSec) const;

    /// Raga timeline: phrase windows feeding the n-gram analyzer.
    std::vector<TimedRagaResult> buildRagaTimeline(
        const std::vector<MidiNote> &notes,
        double durationSec) const;

    /// Estimate global key from full-file pitch-class duration histogram.
    void estimateGlobalKey(MidiAnalysisResult &result) const;
  };

} // namespace samvad::analysis
