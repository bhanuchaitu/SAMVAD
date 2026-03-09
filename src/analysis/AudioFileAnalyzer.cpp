// ============================================================================
// AudioFileAnalyzer.cpp — SAMVAD Phase 3.1
// ============================================================================
#include "samvad/analysis/AudioFileAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <numeric>

// JUCE audio format manager for reading WAV / FLAC / MP3 / OGG
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

namespace samvad::analysis
{

  // ============================================================================
  AudioFileAnalyzer::AudioFileAnalyzer() = default;
  AudioFileAnalyzer::~AudioFileAnalyzer() = default;

  void AudioFileAnalyzer::setProgressCallback(ProgressCallback cb)
  {
    progressCb_ = std::move(cb);
  }

  // ----------------------------------------------------------------------------
  AudioAnalysisResult AudioFileAnalyzer::analyze(const std::string &filePath)
  {
    AudioAnalysisResult result;
    result.filePath = filePath;

    if (progressCb_)
      progressCb_(0.0f, "Opening audio file");

    // ------------------------------------------------------------------
    // 1. Open file via JUCE AudioFormatManager
    // ------------------------------------------------------------------
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats(); // WAV, AIFF, FLAC, OGG, MP3

    juce::File juceFile(juce::String(filePath.c_str()));
    if (!juceFile.existsAsFile())
    {
      result.errorMessage = "File not found: " + filePath;
      return result;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(juceFile));

    if (!reader)
    {
      result.errorMessage = "Unsupported or corrupt audio format: " + filePath;
      return result;
    }

    result.sampleRate = static_cast<int>(reader->sampleRate);
    result.channelCount = static_cast<int>(reader->numChannels);
    result.durationSec = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;

    if (progressCb_)
      progressCb_(0.15f, "Reading samples");

    // ------------------------------------------------------------------
    // 2. Read audio into a buffer (mono mix)
    // ------------------------------------------------------------------
    const juce::int64 totalSamples = reader->lengthInSamples;
    const int sr = result.sampleRate;
    const int chans = result.channelCount;
    const int frameSize = frameSize_;

    // We read in chunks to avoid huge allocations
    juce::AudioBuffer<float> buffer(chans, frameSize);

    std::vector<double> onsetTimes;

    double prevRms = 0.0;
    bool inNote = false;
    double noteStart = 0.0;
    double noteEnergy = 0.0;
    double lastOnset = -999.0;

    // For pitch estimation we keep a small mono window
    std::vector<float> monoFrame(static_cast<size_t>(frameSize), 0.0f);

    juce::int64 samplePos = 0;
    while (samplePos < totalSamples)
    {
      int samplesToRead = static_cast<int>(
          std::min(static_cast<juce::int64>(frameSize), totalSamples - samplePos));

      buffer.clear();
      reader->read(&buffer, 0, samplesToRead, samplePos, true, true);

      // Build mono mix
      for (int i = 0; i < samplesToRead; ++i)
        monoFrame[static_cast<size_t>(i)] = 0.0f;
      for (int c = 0; c < chans; ++c)
      {
        const float *ch = buffer.getReadPointer(c);
        for (int i = 0; i < samplesToRead; ++i)
          monoFrame[static_cast<size_t>(i)] += ch[i];
      }
      if (chans > 0)
        for (int i = 0; i < samplesToRead; ++i)
          monoFrame[static_cast<size_t>(i)] /= static_cast<float>(chans);

      // RMS energy of this frame
      double rms = 0.0;
      for (int i = 0; i < samplesToRead; ++i)
      {
        double s = monoFrame[static_cast<size_t>(i)];
        rms += s * s;
      }
      rms = std::sqrt(rms / samplesToRead);

      double frameSec = static_cast<double>(samplePos) / sr;
      double frameDurSec = static_cast<double>(samplesToRead) / sr;

      // Simple onset detection: RMS crosses threshold upward
      if (!inNote && rms >= onsetThreshold_ && prevRms < onsetThreshold_)
      {
        if (frameSec - lastOnset >= minOnsetGapSec_)
        {
          inNote = true;
          noteStart = frameSec;
          noteEnergy = static_cast<float>(rms);
          lastOnset = frameSec;
          onsetTimes.push_back(frameSec);
        }
      }
      else if (inNote && rms < onsetThreshold_ * 0.5)
      {
        // Note ended
        double dur = frameSec - noteStart;
        int pitchMidi = autocorrelationPitch(
            monoFrame.data(), samplesToRead, sr);

        AudioOnset ao;
        ao.timeSec = noteStart;
        ao.durationSec = std::max(dur, frameDurSec);
        ao.estimatedPitchMidi = pitchMidi;
        ao.energy = static_cast<float>(noteEnergy);
        ao.confidence = (pitchMidi >= 0) ? 0.6f : 0.2f;
        result.onsets.push_back(ao);

        inNote = false;
      }

      prevRms = rms;
      samplePos += samplesToRead;

      if (progressCb_)
      {
        float progress = 0.15f + 0.75f * (static_cast<float>(samplePos) /
                                          static_cast<float>(totalSamples));
        progressCb_(progress, "Analysing frames");
      }
    }

    // Close any still-open note at end of file
    if (inNote)
    {
      int pitchMidi = autocorrelationPitch(monoFrame.data(), frameSize, sr);
      AudioOnset ao;
      ao.timeSec = noteStart;
      ao.durationSec = result.durationSec - noteStart;
      ao.estimatedPitchMidi = pitchMidi;
      ao.energy = static_cast<float>(noteEnergy);
      ao.confidence = (pitchMidi >= 0) ? 0.6f : 0.2f;
      result.onsets.push_back(ao);
    }

    if (progressCb_)
      progressCb_(0.95f, "Estimating BPM");
    result.estimatedBpm = estimateBpm(onsetTimes);
    if (progressCb_)
      progressCb_(1.0f, "Done");

    return result;
  }

  // ----------------------------------------------------------------------------
  // estimateBpm
  // ----------------------------------------------------------------------------
  double AudioFileAnalyzer::estimateBpm(
      const std::vector<double> &onsetTimes) const
  {
    if (onsetTimes.size() < 4)
      return 120.0;

    // Inter-onset intervals
    std::vector<double> ioi;
    ioi.reserve(onsetTimes.size() - 1);
    for (size_t i = 1; i < onsetTimes.size(); ++i)
      ioi.push_back(onsetTimes[i] - onsetTimes[i - 1]);

    // Histogram with 2ms resolution from 0–2s
    const int bins = 1000;
    const double binSec = 0.002;
    std::vector<int> hist(static_cast<size_t>(bins), 0);

    for (double d : ioi)
    {
      int bin = static_cast<int>(d / binSec);
      if (bin >= 0 && bin < bins)
        hist[static_cast<size_t>(bin)]++;
    }

    // Peak in histogram → dominant IOI → BPM
    auto peakBin = static_cast<int>(
        std::max_element(hist.begin(), hist.end()) - hist.begin());

    double dominantIoi = (peakBin + 0.5) * binSec;
    if (dominantIoi < 0.01)
      return 120.0;

    double bpm = 60.0 / dominantIoi;
    // If BPM is too high/low, halve/double
    while (bpm > 200.0)
      bpm /= 2.0;
    while (bpm < 60.0)
      bpm *= 2.0;

    return bpm;
  }

  // ----------------------------------------------------------------------------
  // autocorrelationPitch
  // ----------------------------------------------------------------------------
  int AudioFileAnalyzer::autocorrelationPitch(const float *samples,
                                              int numSamples,
                                              int sampleRate) const
  {
    if (numSamples < 512 || sampleRate <= 0)
      return -1;

    // Lag range corresponding to 50 Hz – 2000 Hz
    const int lagMin = sampleRate / 2000;
    const int lagMax = std::min(sampleRate / 50, numSamples / 2);

    double bestCorr = -1.0;
    int bestLag = -1;

    for (int lag = lagMin; lag < lagMax; ++lag)
    {
      double corr = 0.0;
      for (int i = 0; i < numSamples - lag; ++i)
        corr += static_cast<double>(samples[i]) *
                static_cast<double>(samples[i + lag]);

      if (corr > bestCorr)
      {
        bestCorr = corr;
        bestLag = lag;
      }
    }

    if (bestLag <= 0 || bestCorr <= 0.0)
      return -1;

    double freqHz = static_cast<double>(sampleRate) / bestLag;
    double midi = 69.0 + 12.0 * std::log2(freqHz / 440.0);
    int midiNote = static_cast<int>(std::round(midi));

    return (midiNote >= 0 && midiNote <= 127) ? midiNote : -1;
  }

} // namespace samvad::analysis
