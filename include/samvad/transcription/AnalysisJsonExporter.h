// ============================================================================
// SAMVAD — AnalysisJsonExporter (Phase 4: Exact Note Pipeline — Data Export)
// Writes structured JSON analysis files with chord timeline, raga shifts,
// tempo map, gamaka events, and per-note data using nlohmann/json.
// ============================================================================
#pragma once

#include "samvad/transcription/AudioTranscriber.h"
#include "samvad/transcription/HarmonicBedExtractor.h"
#include "samvad/transcription/MicrotonalAnalyzer.h"
#include "samvad/indian/GamakaDetector.h"
#include "samvad/analysis/MidiFileAnalyzer.h"
#include "samvad/analysis/StructuralAnalyzer.h"

#include <string>
#include <vector>

namespace samvad::transcription
{

  // ========================================================================
  // Configuration
  // ========================================================================

  struct JsonExportConfig
  {
    bool prettyPrint = true;          ///< indent JSON output
    int indent = 2;                   ///< indent width
    bool includeNotes = true;         ///< include per-note array
    bool includePitchContour = false; ///< include raw pitch contour (large)
    bool includeChordTimeline = true;
    bool includeRagaTimeline = true;
    bool includeGamakas = true;
    bool includeStructure = true;
    bool includeTempoMap = true;
    bool includeMetadata = true;
  };

  // ========================================================================
  // Combined analysis data for export
  // ========================================================================

  struct FullAnalysisData
  {
    // Source info
    std::string sourceFilePath;
    double durationSec = 0.0;
    int sampleRate = 0;

    // Stage 1: Transcription
    std::vector<TranscribedNote> notes;
    std::vector<PitchContourPoint> contour;

    // Stage 2: Harmonic bed
    std::vector<HarmonicSlice> chordSlices;
    std::string estimatedKey;

    // Stage 3: Microtonal analysis
    std::vector<MicrotonalNote> microtonalNotes;
    std::vector<GamakaEvent> gamakas;
    std::vector<RagaShift> ragaTimeline;
    std::string topRagaName;
    float topRagaConfidence = 0.0f;

    // Structural
    std::vector<analysis::StructuralSegment> structure;
    std::string form;

    // Tempo
    std::vector<analysis::TempoEvent> tempoMap;
    double avgBpm = 120.0;
  };

  // ========================================================================
  // AnalysisJsonExporter
  // ========================================================================

  class AnalysisJsonExporter
  {
  public:
    AnalysisJsonExporter();
    ~AnalysisJsonExporter();

    /// Configure export parameters.
    void configure(const JsonExportConfig &config);

    /// Export full analysis data to a JSON file.
    /// Returns true on success.
    bool exportToFile(const std::string &outputPath,
                      const FullAnalysisData &data);

    /// Export to a JSON string (for embedding/logging).
    [[nodiscard]] std::string exportToString(
        const FullAnalysisData &data);

    /// Get last error message.
    [[nodiscard]] const std::string &getLastError() const { return lastError_; }

  private:
    JsonExportConfig config_;
    std::string lastError_;
  };

} // namespace samvad::transcription
