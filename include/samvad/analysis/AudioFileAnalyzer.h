// ============================================================================
// AudioFileAnalyzer.h — SAMVAD Phase 3.1
// WAV / FLAC / MP3 / OGG file loading + energy-based onset detection.
// Pitch estimation is basic autocorrelation; CREPE integration is deferred
// to Phase 3.3.
// ============================================================================
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace samvad::analysis
{

  /// A detected onset (note-like event) extracted from an audio file.
  struct AudioOnset
  {
    double timeSec;         ///< onset time from file beginning
    double durationSec;     ///< estimated note duration
    int estimatedPitchMidi; ///< rough MIDI pitch (-1 if unpitched / unknown)
    float energy;           ///< RMS energy at onset (0–1)
    float confidence;       ///< pitch-estimate confidence (0–1)
  };

  struct AudioAnalysisResult
  {
    std::string filePath;
    std::string errorMessage; ///< non-empty if load failed

    double durationSec = 0.0;
    int sampleRate = 0;
    int channelCount = 0;
    double estimatedBpm = 120.0;

    std::vector<AudioOnset> onsets;

    bool success() const { return errorMessage.empty(); }
  };

  // ============================================================================
  // AudioFileAnalyzer
  // ============================================================================

  class AudioFileAnalyzer
  {
  public:
    AudioFileAnalyzer();
    ~AudioFileAnalyzer();

    /// Load and analyze an audio file.
    /// Supported formats: WAV (always), MP3/FLAC/OGG when JUCE formats linked.
    AudioAnalysisResult analyze(const std::string &filePath);

    // -----------------------------------------------------------------------
    // Configuration
    // -----------------------------------------------------------------------

    /// RMS energy threshold for onset detection (0.0–1.0, default 0.1).
    void setOnsetEnergyThreshold(float t) { onsetThreshold_ = t; }

    /// Minimum silence gap between adjacent onsets (seconds, default 0.05).
    void setMinOnsetGapSec(double s) { minOnsetGapSec_ = s; }

    /// Analysis frame size in samples (default 2048).
    void setFrameSize(int samples) { frameSize_ = samples; }

    using ProgressCallback = std::function<void(float, const std::string &)>;
    void setProgressCallback(ProgressCallback cb);

  private:
    float onsetThreshold_ = 0.1f;
    double minOnsetGapSec_ = 0.05;
    int frameSize_ = 2048;
    ProgressCallback progressCb_;

    /// Estimate BPM from onset time series (autocorrelation of IOI histogram).
    double estimateBpm(const std::vector<double> &onsetTimes) const;

    /// Autocorrelation-based pitch estimate for a mono audio frame.
    /// Returns MIDI note number or -1 if pitch is ambiguous.
    int autocorrelationPitch(const float *samples, int numSamples,
                             int sampleRate) const;
  };

} // namespace samvad::analysis
