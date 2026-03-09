// ============================================================================
// SAMVAD — ExactNotePipeline (Phase 4: Master Pipeline Coordinator)
// Orchestrates the 3-stage pipeline:
//   Stage 1: ONNX transcription (AudioTranscriber)
//   Stage 2: Harmonic bed extraction (HarmonicBedExtractor → ChordDetector)
//   Stage 3: Microtonal analysis (MicrotonalAnalyzer → RagaDetector)
// Then exports MIDI + JSON.
// ============================================================================
#pragma once

#include "samvad/transcription/AudioTranscriber.h"
#include "samvad/transcription/HarmonicBedExtractor.h"
#include "samvad/transcription/MicrotonalAnalyzer.h"
#include "samvad/transcription/MidiExporter.h"
#include "samvad/transcription/AnalysisJsonExporter.h"

#include <functional>
#include <memory>
#include <string>

namespace samvad::transcription
{

  // ========================================================================
  // Pipeline configuration
  // ========================================================================

  struct PipelineConfig
  {
    TranscriberConfig transcriber;
    HarmonicBedConfig harmonicBed;
    MicrotonalConfig microtonal;
    MidiExportConfig midiExport;
    JsonExportConfig jsonExport;

    // Global settings
    std::string inputFilePath;  ///< audio file to analyze
    std::string outputMidiPath; ///< output MIDI path (empty = skip)
    std::string outputJsonPath; ///< output JSON path (empty = skip)
    bool runAllStages = true;   ///< run full pipeline
    bool exportMidi = true;
    bool exportJson = true;
  };

  // ========================================================================
  // Pipeline result
  // ========================================================================

  struct PipelineResult
  {
    bool success = false;
    std::string errorMessage;

    // Stage results
    TranscriptionResult transcription;
    HarmonicBedResult harmonicBed;
    MicrotonalResult microtonal;

    // Structural analysis (computed from chord timeline)
    std::vector<analysis::StructuralSegment> structure;
    std::string form;

    // Export status
    bool midiExported = false;
    bool jsonExported = false;
    std::string midiPath;
    std::string jsonPath;

    // Timing
    double totalProcessingMs = 0.0;
    double transcriptionMs = 0.0;
    double harmonicMs = 0.0;
    double microtonalMs = 0.0;
    double exportMs = 0.0;
  };

  using PipelineProgressCallback =
      std::function<void(float progress, const std::string &stage)>;

  // ========================================================================
  // ExactNotePipeline
  // ========================================================================

  class ExactNotePipeline
  {
  public:
    ExactNotePipeline();
    ~ExactNotePipeline();

    // Non-copyable
    ExactNotePipeline(const ExactNotePipeline &) = delete;
    ExactNotePipeline &operator=(const ExactNotePipeline &) = delete;
    ExactNotePipeline(ExactNotePipeline &&) noexcept;
    ExactNotePipeline &operator=(ExactNotePipeline &&) noexcept;

    /// Configure the pipeline.
    void configure(const PipelineConfig &config);

    /// Run the full pipeline on an audio file.
    PipelineResult run(const std::string &audioFilePath);

    /// Run with custom output paths.
    PipelineResult run(const std::string &audioFilePath,
                       const std::string &midiOutputPath,
                       const std::string &jsonOutputPath);

    /// Set progress callback.
    void setProgressCallback(PipelineProgressCallback cb);

    /// Check if ONNX model is loaded and ready.
    [[nodiscard]] bool isReady() const;

    /// Get the assembled FullAnalysisData from last run (for UI).
    [[nodiscard]] const FullAnalysisData &getLastAnalysis() const
    {
      return lastAnalysis_;
    }

  private:
    PipelineConfig config_;
    PipelineProgressCallback progressCb_;
    FullAnalysisData lastAnalysis_;

    std::unique_ptr<AudioTranscriber> transcriber_;
    std::unique_ptr<HarmonicBedExtractor> harmonicExtractor_;
    std::unique_ptr<MicrotonalAnalyzer> microtonalAnalyzer_;
    std::unique_ptr<MidiExporter> midiExporter_;
    std::unique_ptr<AnalysisJsonExporter> jsonExporter_;

    void reportProgress(float progress, const std::string &stage);
  };

} // namespace samvad::transcription
