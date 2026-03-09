// ============================================================================
// SAMVAD — ExactNotePipeline Implementation (Phase 4)
// Orchestrates: AudioTranscriber → HarmonicBedExtractor →
//               MicrotonalAnalyzer → MidiExporter → AnalysisJsonExporter
// ============================================================================

#include "samvad/transcription/ExactNotePipeline.h"
#include "samvad/analysis/StructuralAnalyzer.h"

#include <chrono>
#include <stdexcept>

namespace samvad::transcription
{

  // ========================================================================
  // Construction / destruction
  // ========================================================================

  ExactNotePipeline::ExactNotePipeline()
      : transcriber_(std::make_unique<AudioTranscriber>()),
        harmonicExtractor_(std::make_unique<HarmonicBedExtractor>()),
        microtonalAnalyzer_(std::make_unique<MicrotonalAnalyzer>()),
        midiExporter_(std::make_unique<MidiExporter>()),
        jsonExporter_(std::make_unique<AnalysisJsonExporter>())
  {
  }

  ExactNotePipeline::~ExactNotePipeline() = default;

  ExactNotePipeline::ExactNotePipeline(ExactNotePipeline &&) noexcept = default;
  ExactNotePipeline &ExactNotePipeline::operator=(
      ExactNotePipeline &&) noexcept = default;

  // ========================================================================
  // Configuration
  // ========================================================================

  void ExactNotePipeline::configure(const PipelineConfig &config)
  {
    config_ = config;
    harmonicExtractor_->configure(config.harmonicBed);
    microtonalAnalyzer_->configure(config.microtonal);
    midiExporter_->configure(config.midiExport);
    jsonExporter_->configure(config.jsonExport);
  }

  bool ExactNotePipeline::isReady() const
  {
    return transcriber_ && transcriber_->isModelLoaded();
  }

  void ExactNotePipeline::setProgressCallback(PipelineProgressCallback cb)
  {
    progressCb_ = std::move(cb);
    if (transcriber_)
      transcriber_->setProgressCallback(progressCb_);
  }

  void ExactNotePipeline::reportProgress(float progress,
                                         const std::string &stage)
  {
    if (progressCb_)
      progressCb_(progress, stage);
  }

  // ========================================================================
  // Run — entry points
  // ========================================================================

  PipelineResult ExactNotePipeline::run(const std::string &audioFilePath)
  {
    std::string midiOut = config_.exportMidi ? config_.outputMidiPath : "";
    std::string jsonOut = config_.exportJson ? config_.outputJsonPath : "";
    return run(audioFilePath, midiOut, jsonOut);
  }

  PipelineResult ExactNotePipeline::run(
      const std::string &audioFilePath,
      const std::string &midiOutputPath,
      const std::string &jsonOutputPath)
  {
    using Clock = std::chrono::high_resolution_clock;
    PipelineResult result;
    auto pipelineStart = Clock::now();

    // ---- Load model (once) -------------------------------------------
    if (!transcriber_->isModelLoaded())
    {
      reportProgress(0.0f, "Loading transcription model...");
      if (!transcriber_->loadModel(config_.transcriber))
      {
        // Non-fatal: fallback transcription still works
        reportProgress(0.05f, "ONNX model not found — using fallback transcriber");
      }
    }

    // ====================================================================
    // Stage 1 — Transcription
    // ====================================================================
    reportProgress(0.05f, "Stage 1: Transcribing audio...");
    auto t1 = Clock::now();

    result.transcription = transcriber_->transcribe(audioFilePath);
    result.transcriptionMs =
        std::chrono::duration<double, std::milli>(Clock::now() - t1).count();

    if (!result.transcription.success())
    {
      result.errorMessage = "Transcription failed: " +
                            result.transcription.errorMessage;
      return result;
    }

    reportProgress(0.35f, "Stage 1 complete: " +
                              std::to_string(result.transcription.notes.size()) +
                              " notes found.");

    // ====================================================================
    // Stage 2 — Harmonic Bed
    // ====================================================================
    reportProgress(0.36f, "Stage 2: Extracting harmonic bed...");
    auto t2 = Clock::now();

    result.harmonicBed = harmonicExtractor_->extractWithKey(
        result.transcription.notes,
        result.transcription.durationSec);

    result.harmonicMs =
        std::chrono::duration<double, std::milli>(Clock::now() - t2).count();

    reportProgress(0.55f, "Stage 2 complete: " +
                              std::to_string(result.harmonicBed.slices.size()) +
                              " chord windows.");

    // ====================================================================
    // Stage 3 — Microtonal / Indian Brain
    // ====================================================================
    reportProgress(0.56f, "Stage 3: Indian Brain analysis...");
    auto t3 = Clock::now();

    result.microtonal = microtonalAnalyzer_->analyze(
        result.transcription.notes,
        result.transcription.contour);

    result.microtonalMs =
        std::chrono::duration<double, std::milli>(Clock::now() - t3).count();

    reportProgress(0.72f, "Stage 3 complete: raga = " +
                              result.microtonal.topRagaName);

    // ====================================================================
    // Structural Analysis (from chord timeline)
    // ====================================================================
    {
      auto chordTimeline = result.harmonicBed.toChordTimeline();
      if (!chordTimeline.empty())
      {
        analysis::StructuralAnalyzer structAnalyzer;
        auto structResult = structAnalyzer.analyze(
            chordTimeline, result.transcription.durationSec);
        result.structure = structResult.segments;
        result.form = structResult.form;
      }
    }

    // ====================================================================
    // Assemble FullAnalysisData for export
    // ====================================================================
    lastAnalysis_.sourceFilePath = audioFilePath;
    lastAnalysis_.durationSec = result.transcription.durationSec;
    lastAnalysis_.sampleRate = result.transcription.sampleRate;
    lastAnalysis_.notes = result.transcription.notes;
    lastAnalysis_.contour = result.transcription.contour;
    lastAnalysis_.chordSlices = result.harmonicBed.slices;
    lastAnalysis_.estimatedKey = result.harmonicBed.estimatedKeyName;
    lastAnalysis_.microtonalNotes = result.microtonal.notes;
    lastAnalysis_.gamakas = result.microtonal.gamakas;
    lastAnalysis_.ragaTimeline = result.microtonal.ragaTimeline;
    lastAnalysis_.topRagaName = result.microtonal.topRagaName;
    lastAnalysis_.topRagaConfidence = result.microtonal.topRagaConfidence;
    lastAnalysis_.structure = result.structure;
    lastAnalysis_.form = result.form;
    lastAnalysis_.avgBpm = 120.0; // default; tempo analysis could be added

    // ====================================================================
    // Export MIDI
    // ====================================================================
    auto t4 = Clock::now();
    if (!midiOutputPath.empty())
    {
      reportProgress(0.80f, "Exporting MIDI...");
      result.midiExported = midiExporter_->exportToFile(
          midiOutputPath,
          result.transcription.notes,
          result.harmonicBed.slices,
          lastAnalysis_.avgBpm);
      result.midiPath = midiOutputPath;
      if (!result.midiExported)
        result.errorMessage += " MIDI export: " +
                               midiExporter_->getLastError();
    }

    // ====================================================================
    // Export JSON
    // ====================================================================
    if (!jsonOutputPath.empty())
    {
      reportProgress(0.90f, "Exporting JSON analysis...");
      result.jsonExported = jsonExporter_->exportToFile(
          jsonOutputPath, lastAnalysis_);
      result.jsonPath = jsonOutputPath;
      if (!result.jsonExported)
        result.errorMessage += " JSON export: " +
                               jsonExporter_->getLastError();
    }

    result.exportMs =
        std::chrono::duration<double, std::milli>(Clock::now() - t4).count();

    // ====================================================================
    // Done
    // ====================================================================
    result.totalProcessingMs =
        std::chrono::duration<double, std::milli>(
            Clock::now() - pipelineStart)
            .count();
    result.success = true;

    reportProgress(1.0f, "Pipeline complete in " +
                             std::to_string(
                                 static_cast<int>(result.totalProcessingMs)) +
                             " ms.");
    return result;
  }

} // namespace samvad::transcription
