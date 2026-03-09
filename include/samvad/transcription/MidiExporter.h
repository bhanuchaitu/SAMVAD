// ============================================================================
// SAMVAD — MidiExporter (Phase 4: Exact Note Pipeline — Data Export)
// Writes MIDI files from transcribed notes with pitch-bend events.
// Uses JUCE MidiFile/MidiMessage for standard MIDI output.
// ============================================================================
#pragma once

#include "samvad/transcription/AudioTranscriber.h"
#include "samvad/transcription/HarmonicBedExtractor.h"
#include "samvad/analysis/MidiFileAnalyzer.h"

#include <string>
#include <vector>

namespace samvad::transcription
{

  // ========================================================================
  // Configuration
  // ========================================================================

  struct MidiExportConfig
  {
    int ticksPerQuarterNote = 480;   ///< MIDI resolution
    double defaultBpm = 120.0;       ///< fallback tempo
    bool includePitchBend = true;    ///< write pitch-bend events
    bool includeChordTrack = true;   ///< chord markers as text events
    bool includeTempoTrack = true;   ///< tempo map track
    int pitchBendRangeSemitones = 2; ///< pitch wheel range (+/- semitones)
    float minVelocity = 0.01f;       ///< ignore notes below this velocity
    std::string trackName = "SAMVAD Transcription";
  };

  // ========================================================================
  // MidiExporter
  // ========================================================================

  class MidiExporter
  {
  public:
    MidiExporter();
    ~MidiExporter();

    /// Configure export parameters.
    void configure(const MidiExportConfig &config);

    /// Export transcribed notes to a MIDI file.
    /// Returns true on success, false on error.
    bool exportToFile(const std::string &outputPath,
                      const std::vector<TranscribedNote> &notes,
                      double bpm = 120.0);

    /// Export with chord markers as MIDI text events on a separate track.
    bool exportToFile(const std::string &outputPath,
                      const std::vector<TranscribedNote> &notes,
                      const std::vector<HarmonicSlice> &chords,
                      double bpm = 120.0);

    /// Export with chord markers + tempo map.
    bool exportToFile(const std::string &outputPath,
                      const std::vector<TranscribedNote> &notes,
                      const std::vector<HarmonicSlice> &chords,
                      const std::vector<analysis::TempoEvent> &tempoEvents);

    /// Get last error message.
    [[nodiscard]] const std::string &getLastError() const { return lastError_; }

  private:
    MidiExportConfig config_;
    std::string lastError_;

    /// Convert time in seconds to MIDI ticks.
    int secondsToTicks(double seconds, double bpm) const;

    /// Convert pitch-bend in cents to MIDI pitch-wheel value (0-16383).
    int centsToMidiPitchWheel(float cents) const;
  };

} // namespace samvad::transcription
