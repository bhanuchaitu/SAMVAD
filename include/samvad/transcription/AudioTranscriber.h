// ============================================================================
// SAMVAD — AudioTranscriber (Phase 4: Exact Note Pipeline — Stage 1)
// Polyphonic audio-to-MIDI transcription via ONNX Runtime (Basic Pitch).
// Ingests WAV audio buffer, returns structured MIDI note-on/note-off events
// plus pitch-bend data for microtonal analysis.
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace samvad::transcription
{

  // ========================================================================
  // Data structures
  // ========================================================================

  /// A single transcribed note with exact timing and optional pitch bend.
  struct TranscribedNote
  {
    int pitchMidi;        ///< 0-127 MIDI note number (12-TET grid)
    double startSec;      ///< note-on time from file start
    double endSec;        ///< note-off time
    double durationSec;   ///< endSec - startSec
    float velocity;       ///< estimated velocity 0.0-1.0
    float confidence;     ///< transcription confidence 0.0-1.0
    float pitchBendCents; ///< deviation from 12-TET in cents (-100..+100)
    bool hasPitchBend;    ///< true if significant pitch bend detected
  };

  /// Pitch contour sample: continuous pitch over time.
  struct PitchContourPoint
  {
    double timeSec;
    float frequencyHz;      ///< estimated f0
    float confidence;       ///< voicing probability
    float centsFromNearest; ///< deviation from nearest MIDI note in cents
    int nearestMidi;        ///< nearest 12-TET MIDI note
  };

  /// Configuration for the transcriber.
  struct TranscriberConfig
  {
    float onsetThreshold = 0.5f;      ///< note onset detection sensitivity
    float frameThreshold = 0.3f;      ///< per-frame activation threshold
    float minNoteDurationSec = 0.05f; ///< ignore notes shorter than this
    int modelSampleRate = 22050;      ///< Basic Pitch expects 22050 Hz
    int hopSize = 256;                ///< hop size for frame-level output
    bool extractPitchContour = true;  ///< also produce continuous f0 contour
    bool enableGPU = false;           ///< try GPU execution provider
    std::string modelPath;            ///< path to .onnx model file (auto-detected if empty)
  };

  /// Full transcription result.
  struct TranscriptionResult
  {
    std::string filePath;
    std::string errorMessage;

    double durationSec = 0.0;
    int sampleRate = 0;

    std::vector<TranscribedNote> notes;     ///< polyphonic MIDI notes
    std::vector<PitchContourPoint> contour; ///< continuous pitch contour

    /// Per-frame note activation matrix [time_frames x 88 keys]
    /// Row-major, 88 values per frame (A0=21 to C8=108).
    std::vector<float> noteActivations;
    int numTimeFrames = 0;

    bool success() const { return errorMessage.empty(); }
  };

  using TranscriptionProgressCallback =
      std::function<void(float progress, const std::string &stage)>;

  // ========================================================================
  // AudioTranscriber
  // ========================================================================

  /// Polyphonic audio transcription engine backed by ONNX Runtime.
  /// Loads a Basic-Pitch-compatible ONNX model and runs inference on
  /// audio buffers to produce exact MIDI note events + pitch contours.
  class AudioTranscriber
  {
  public:
    AudioTranscriber();
    ~AudioTranscriber();

    // Non-copyable
    AudioTranscriber(const AudioTranscriber &) = delete;
    AudioTranscriber &operator=(const AudioTranscriber &) = delete;
    AudioTranscriber(AudioTranscriber &&) noexcept;
    AudioTranscriber &operator=(AudioTranscriber &&) noexcept;

    /// Load ONNX model from file. Call before transcribe().
    /// If config.modelPath is empty, looks for "basic_pitch.onnx"
    /// in the executable directory.
    bool loadModel(const TranscriberConfig &config = {});

    /// Check if model is loaded and ready.
    [[nodiscard]] bool isModelLoaded() const;

    /// Transcribe an audio file (WAV/FLAC/MP3/OGG).
    TranscriptionResult transcribe(const std::string &filePath);

    /// Transcribe from raw PCM float samples (mono, at model sample rate).
    TranscriptionResult transcribeBuffer(const float *samples,
                                         int numSamples,
                                         int sampleRate);

    /// Set progress callback for long-running transcriptions.
    void setProgressCallback(TranscriptionProgressCallback cb);

    /// Get configuration.
    [[nodiscard]] const TranscriberConfig &getConfig() const { return config_; }

  private:
    TranscriberConfig config_;
    TranscriptionProgressCallback progressCb_;

    class Impl;
    std::unique_ptr<Impl> pImpl_;

    // Internal pipeline stages
    std::vector<float> loadAndResample(const std::string &filePath,
                                       int &outSampleRate,
                                       double &outDuration);
    void runInference(const std::vector<float> &audio,
                      TranscriptionResult &result);
    void postProcessNotes(TranscriptionResult &result);
    void extractPitchContour(const std::vector<float> &audio,
                             TranscriptionResult &result);
  };

} // namespace samvad::transcription
