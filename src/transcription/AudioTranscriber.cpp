// ============================================================================
// SAMVAD — AudioTranscriber Implementation (Phase 4)
// ONNX Runtime backend for polyphonic audio-to-MIDI transcription.
// When ONNX is unavailable, falls back to autocorrelation pitch detection.
// ============================================================================

#include "samvad/transcription/AudioTranscriber.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <numeric>

#ifdef SAMVAD_HAS_ONNX
#include <onnxruntime_cxx_api.h>
#endif

#ifndef SAMVAD_HAS_ONNX
namespace
{
  using TR_ = samvad::transcription::TranscriptionResult;
  using TN_ = samvad::transcription::TranscribedNote;

  void fallbackTranscribe(const std::vector<float> &audio, TR_ &result)
  {
    const int sr = 22050, frameSize = 2048, hopSize = 512;
    float prevEnergy = 0.0f;
    bool inNote = false;
    double noteStart = 0.0;
    int currentPitch = 0;
    float currentVelocity = 0.0f;

    for (size_t i = 0; i + frameSize < audio.size(); i += static_cast<size_t>(hopSize))
    {
      float energy = 0.0f;
      for (int j = 0; j < frameSize; ++j)
        energy += audio[i + j] * audio[i + j];
      energy /= static_cast<float>(frameSize);
      double timeSec = static_cast<double>(i) / static_cast<double>(sr);
      float onset = energy - prevEnergy;
      prevEnergy = energy;

      if (!inNote && onset > 0.01f && energy > 0.001f)
      {
        float bestCorr = 0.0f;
        int bestLag = 0;
        int minLag = sr / 2000, maxLag = std::min(sr / 50, frameSize / 2);
        for (int lag = minLag; lag < maxLag; ++lag)
        {
          float corr = 0.0f, e = 0.0f;
          for (int j = 0; j < frameSize - lag; ++j)
          {
            corr += audio[i + j] * audio[i + j + lag];
            e += audio[i + j] * audio[i + j];
          }
          if (e > 1e-10f)
            corr /= e;
          if (corr > bestCorr)
          {
            bestCorr = corr;
            bestLag = lag;
          }
        }
        if (bestLag > 0 && bestCorr > 0.6f)
        {
          float freq = static_cast<float>(sr) / static_cast<float>(bestLag);
          int midi = std::clamp(static_cast<int>(
                                    std::round(69.0f + 12.0f * std::log2(freq / 440.0f))),
                                0, 127);
          inNote = true;
          noteStart = timeSec;
          currentPitch = midi;
          currentVelocity = std::min(std::sqrt(energy) * 10.0f, 1.0f);
        }
      }
      else if (inNote && energy < 0.0005f)
      {
        double dur = timeSec - noteStart;
        if (dur > 0.05)
        {
          TN_ n{};
          n.pitchMidi = currentPitch;
          n.startSec = noteStart;
          n.endSec = timeSec;
          n.durationSec = dur;
          n.velocity = currentVelocity;
          n.confidence = 0.5f;
          result.notes.push_back(n);
        }
        inNote = false;
      }
    }
    if (inNote)
    {
      double endT = static_cast<double>(audio.size()) / static_cast<double>(sr);
      double dur = endT - noteStart;
      if (dur > 0.05)
      {
        TN_ n{};
        n.pitchMidi = currentPitch;
        n.startSec = noteStart;
        n.endSec = endT;
        n.durationSec = dur;
        n.velocity = currentVelocity;
        n.confidence = 0.5f;
        result.notes.push_back(n);
      }
    }
  }
} // anonymous namespace
#endif

namespace samvad::transcription
{

  // ========================================================================
  // Impl (PIMPL) — holds ONNX session or fallback state
  // ========================================================================

  class AudioTranscriber::Impl
  {
  public:
#ifdef SAMVAD_HAS_ONNX
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "samvad"};
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
    bool modelLoaded = false;
#else
    bool modelLoaded = false; // fallback mode
#endif
  };

  // ========================================================================
  // Construction / destruction
  // ========================================================================

  AudioTranscriber::AudioTranscriber()
      : pImpl_(std::make_unique<Impl>())
  {
  }

  AudioTranscriber::~AudioTranscriber() = default;

  AudioTranscriber::AudioTranscriber(AudioTranscriber &&) noexcept = default;
  AudioTranscriber &AudioTranscriber::operator=(AudioTranscriber &&) noexcept = default;

  // ========================================================================
  // Model loading
  // ========================================================================

  bool AudioTranscriber::loadModel(const TranscriberConfig &config)
  {
    config_ = config;

#ifdef SAMVAD_HAS_ONNX
    try
    {
      pImpl_->sessionOptions.SetIntraOpNumThreads(4);
      pImpl_->sessionOptions.SetGraphOptimizationLevel(
          GraphOptimizationLevel::ORT_ENABLE_ALL);

      if (config_.enableGPU)
      {
        // Try CUDA provider first, fall back to CPU
        try
        {
          OrtCUDAProviderOptions cuda_options;
          pImpl_->sessionOptions.AppendExecutionProvider_CUDA(cuda_options);
        }
        catch (...)
        {
          // GPU not available, continue with CPU
        }
      }

      std::string modelPath = config_.modelPath;
      if (modelPath.empty())
      {
        // Look for basic_pitch.onnx next to the executable
        auto exeDir = juce::File::getSpecialLocation(
                          juce::File::currentExecutableFile)
                          .getParentDirectory();
        auto modelFile = exeDir.getChildFile("basic_pitch.onnx");
        if (modelFile.existsAsFile())
          modelPath = modelFile.getFullPathName().toStdString();
        else
          return false; // model not found
      }

#ifdef _WIN32
      std::wstring wpath(modelPath.begin(), modelPath.end());
      pImpl_->session = std::make_unique<Ort::Session>(
          pImpl_->env, wpath.c_str(), pImpl_->sessionOptions);
#else
      pImpl_->session = std::make_unique<Ort::Session>(
          pImpl_->env, modelPath.c_str(), pImpl_->sessionOptions);
#endif
      pImpl_->modelLoaded = true;
      return true;
    }
    catch (const std::exception &)
    {
      pImpl_->modelLoaded = false;
      return false;
    }
#else
    // No ONNX — use autocorrelation fallback
    pImpl_->modelLoaded = true; // "ready" with fallback
    return true;
#endif
  }

  bool AudioTranscriber::isModelLoaded() const
  {
    return pImpl_ && pImpl_->modelLoaded;
  }

  void AudioTranscriber::setProgressCallback(TranscriptionProgressCallback cb)
  {
    progressCb_ = std::move(cb);
  }

  // ========================================================================
  // Audio loading + resampling
  // ========================================================================

  std::vector<float> AudioTranscriber::loadAndResample(
      const std::string &filePath,
      int &outSampleRate,
      double &outDuration)
  {
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    juce::File audioFile(filePath);
    if (!audioFile.existsAsFile())
      return {};

    std::unique_ptr<juce::AudioFormatReader> reader(
        formatManager.createReaderFor(audioFile));
    if (!reader)
      return {};

    outSampleRate = static_cast<int>(reader->sampleRate);
    auto totalSamples = static_cast<int>(reader->lengthInSamples);
    auto numChannels = static_cast<int>(reader->numChannels);
    outDuration = static_cast<double>(totalSamples) / reader->sampleRate;

    // Read all samples
    juce::AudioBuffer<float> buffer(numChannels, totalSamples);
    reader->read(&buffer, 0, totalSamples, 0, true, true);

    // Mix to mono
    std::vector<float> mono(static_cast<size_t>(totalSamples));
    if (numChannels == 1)
    {
      auto *ch = buffer.getReadPointer(0);
      std::copy(ch, ch + totalSamples, mono.begin());
    }
    else
    {
      for (int i = 0; i < totalSamples; ++i)
      {
        float sum = 0.0f;
        for (int c = 0; c < numChannels; ++c)
          sum += buffer.getSample(c, i);
        mono[static_cast<size_t>(i)] = sum / static_cast<float>(numChannels);
      }
    }

    // Resample to model sample rate if needed
    if (outSampleRate != config_.modelSampleRate && config_.modelSampleRate > 0)
    {
      double ratio = static_cast<double>(config_.modelSampleRate) /
                     static_cast<double>(outSampleRate);
      auto newSize = static_cast<size_t>(
          static_cast<double>(mono.size()) * ratio);
      std::vector<float> resampled(newSize);

      // Linear interpolation resampling (simple but effective)
      for (size_t i = 0; i < newSize; ++i)
      {
        double srcPos = static_cast<double>(i) / ratio;
        auto idx = static_cast<size_t>(srcPos);
        float frac = static_cast<float>(srcPos - static_cast<double>(idx));
        if (idx + 1 < mono.size())
          resampled[i] = mono[idx] * (1.0f - frac) + mono[idx + 1] * frac;
        else if (idx < mono.size())
          resampled[i] = mono[idx];
      }

      outSampleRate = config_.modelSampleRate;
      return resampled;
    }

    return mono;
  }

  // ========================================================================
  // ONNX inference
  // ========================================================================

  void AudioTranscriber::runInference(const std::vector<float> &audio,
                                      TranscriptionResult &result)
  {
    if (progressCb_)
      progressCb_(0.3f, "Running ML inference...");

#ifdef SAMVAD_HAS_ONNX
    if (!pImpl_->session)
      return;

    try
    {
      Ort::AllocatorWithDefaultOptions allocator;
      auto memoryInfo = Ort::MemoryInfo::CreateCpu(
          OrtArenaAllocator, OrtMemTypeDefault);

      // Basic Pitch expects [1, num_samples] input
      std::array<int64_t, 2> inputShape = {
          1, static_cast<int64_t>(audio.size())};
      auto inputTensor = Ort::Value::CreateTensor<float>(
          memoryInfo, const_cast<float *>(audio.data()),
          audio.size(), inputShape.data(), inputShape.size());

      // Run inference
      const char *inputNames[] = {"input"};
      const char *outputNames[] = {"note", "onset", "contour"};

      auto outputTensors = pImpl_->session->Run(
          Ort::RunOptions{nullptr},
          inputNames, &inputTensor, 1,
          outputNames, 3);

      // Parse note activations [1, time_frames, 88]
      auto &noteOutput = outputTensors[0];
      auto noteInfo = noteOutput.GetTensorTypeAndShapeInfo();
      auto noteShape = noteInfo.GetShape();

      result.numTimeFrames = static_cast<int>(noteShape[1]);
      int numNotes = static_cast<int>(noteShape[2]); // 88

      const float *noteData = noteOutput.GetTensorData<float>();
      result.noteActivations.assign(
          noteData,
          noteData + result.numTimeFrames * numNotes);

      // Parse onset activations [1, time_frames, 88]
      const float *onsetData = outputTensors[1].GetTensorData<float>();

      // Post-process: convert activations to note events
      double hopDuration = static_cast<double>(config_.hopSize) /
                           static_cast<double>(config_.modelSampleRate);

      // For each pitch, find onset-triggered note regions
      for (int pitch = 0; pitch < numNotes; ++pitch)
      {
        int midiNote = pitch + 21; // A0 = MIDI 21
        bool noteActive = false;
        double noteStart = 0.0;
        float maxActivation = 0.0f;

        for (int t = 0; t < result.numTimeFrames; ++t)
        {
          int idx = t * numNotes + pitch;
          float activation = noteData[idx];
          float onset = onsetData[idx];

          if (!noteActive && onset > config_.onsetThreshold &&
              activation > config_.frameThreshold)
          {
            noteActive = true;
            noteStart = static_cast<double>(t) * hopDuration;
            maxActivation = activation;
          }
          else if (noteActive)
          {
            maxActivation = std::max(maxActivation, activation);
            if (activation < config_.frameThreshold)
            {
              double noteEnd = static_cast<double>(t) * hopDuration;
              double dur = noteEnd - noteStart;
              if (dur >= static_cast<double>(config_.minNoteDurationSec))
              {
                TranscribedNote note;
                note.pitchMidi = midiNote;
                note.startSec = noteStart;
                note.endSec = noteEnd;
                note.durationSec = dur;
                note.velocity = std::min(maxActivation, 1.0f);
                note.confidence = maxActivation;
                note.pitchBendCents = 0.0f;
                note.hasPitchBend = false;
                result.notes.push_back(note);
              }
              noteActive = false;
            }
          }
        }

        // Close any open note at end of file
        if (noteActive)
        {
          double noteEnd = static_cast<double>(result.numTimeFrames) *
                           hopDuration;
          double dur = noteEnd - noteStart;
          if (dur >= static_cast<double>(config_.minNoteDurationSec))
          {
            TranscribedNote note;
            note.pitchMidi = midiNote;
            note.startSec = noteStart;
            note.endSec = noteEnd;
            note.durationSec = dur;
            note.velocity = std::min(maxActivation, 1.0f);
            note.confidence = maxActivation;
            note.pitchBendCents = 0.0f;
            note.hasPitchBend = false;
            result.notes.push_back(note);
          }
        }
      }

      // Sort notes by start time
      std::sort(result.notes.begin(), result.notes.end(),
                [](const TranscribedNote &a, const TranscribedNote &b)
                {
                  return a.startSec < b.startSec;
                });
    }
    catch (const std::exception &e)
    {
      result.errorMessage = std::string("ONNX inference failed: ") + e.what();
    }
#else
    // Fallback: energy-based onset detection + autocorrelation pitch
    // (simplified — uses the same approach as AudioFileAnalyzer)
    fallbackTranscribe(audio, result);
#endif
  }

  // ========================================================================
  // Pitch contour extraction
  // ========================================================================

  void AudioTranscriber::extractPitchContour(
      const std::vector<float> &audio,
      TranscriptionResult &result)
  {
    if (!config_.extractPitchContour || audio.empty())
      return;

    if (progressCb_)
      progressCb_(0.7f, "Extracting pitch contour...");

#ifdef SAMVAD_HAS_ONNX
    // Use the contour output from ONNX model if available
    // (already extracted during inference)
#endif

    // Fallback: simple autocorrelation-based pitch tracking
    const int frameSize = 2048;
    const int hopSize = config_.hopSize > 0 ? config_.hopSize : 256;
    const int sr = config_.modelSampleRate > 0 ? config_.modelSampleRate : 22050;

    for (size_t i = 0; i + frameSize < audio.size(); i += static_cast<size_t>(hopSize))
    {
      // Compute autocorrelation for pitch
      float bestCorr = 0.0f;
      int bestLag = 0;

      // Search from ~50Hz to ~2000Hz
      int minLag = sr / 2000;
      int maxLag = std::min(sr / 50, frameSize / 2);

      for (int lag = minLag; lag < maxLag; ++lag)
      {
        float corr = 0.0f;
        float energy = 0.0f;
        for (int j = 0; j < frameSize - lag; ++j)
        {
          corr += audio[i + j] * audio[i + j + lag];
          energy += audio[i + j] * audio[i + j];
        }
        if (energy > 1e-10f)
          corr /= energy;

        if (corr > bestCorr)
        {
          bestCorr = corr;
          bestLag = lag;
        }
      }

      if (bestLag > 0 && bestCorr > 0.3f)
      {
        float freq = static_cast<float>(sr) / static_cast<float>(bestLag);
        // Convert frequency to nearest MIDI note
        float midiFloat = 69.0f + 12.0f * std::log2(freq / 440.0f);
        int nearestMidi = static_cast<int>(std::round(midiFloat));
        float centsOff = (midiFloat - static_cast<float>(nearestMidi)) * 100.0f;

        PitchContourPoint pt;
        pt.timeSec = static_cast<double>(i) / static_cast<double>(sr);
        pt.frequencyHz = freq;
        pt.confidence = bestCorr;
        pt.centsFromNearest = centsOff;
        pt.nearestMidi = std::clamp(nearestMidi, 0, 127);
        result.contour.push_back(pt);
      }
    }
  }

  // ========================================================================
  // Post-processing
  // ========================================================================

  void AudioTranscriber::postProcessNotes(TranscriptionResult &result)
  {
    if (progressCb_)
      progressCb_(0.8f, "Post-processing notes...");

    // Merge very close duplicate notes on the same pitch
    for (size_t i = 1; i < result.notes.size(); ++i)
    {
      auto &prev = result.notes[i - 1];
      auto &curr = result.notes[i];
      if (prev.pitchMidi == curr.pitchMidi &&
          (curr.startSec - prev.endSec) < 0.03) // gap < 30ms
      {
        prev.endSec = curr.endSec;
        prev.durationSec = prev.endSec - prev.startSec;
        prev.velocity = std::max(prev.velocity, curr.velocity);
        prev.confidence = std::max(prev.confidence, curr.confidence);
        result.notes.erase(result.notes.begin() +
                           static_cast<ptrdiff_t>(i));
        --i;
      }
    }

    // Add pitch-bend from contour data
    if (!result.contour.empty())
    {
      for (auto &note : result.notes)
      {
        // Find contour points overlapping this note
        float totalBend = 0.0f;
        int count = 0;
        for (const auto &pt : result.contour)
        {
          if (pt.timeSec >= note.startSec &&
              pt.timeSec <= note.endSec &&
              pt.nearestMidi == note.pitchMidi)
          {
            totalBend += pt.centsFromNearest;
            count++;
          }
        }
        if (count > 0)
        {
          note.pitchBendCents = totalBend / static_cast<float>(count);
          note.hasPitchBend = std::abs(note.pitchBendCents) > 10.0f;
        }
      }
    }
  }

  // ========================================================================
  // Public API: transcribe from file
  // ========================================================================

  TranscriptionResult AudioTranscriber::transcribe(const std::string &filePath)
  {
    TranscriptionResult result;
    result.filePath = filePath;

    if (!isModelLoaded())
    {
      result.errorMessage = "Model not loaded. Call loadModel() first.";
      return result;
    }

    if (progressCb_)
      progressCb_(0.0f, "Loading audio file...");

    // Stage 1: Load and resample
    int sampleRate = 0;
    double duration = 0.0;
    auto audio = loadAndResample(filePath, sampleRate, duration);

    if (audio.empty())
    {
      result.errorMessage = "Failed to load audio file: " + filePath;
      return result;
    }

    result.sampleRate = sampleRate;
    result.durationSec = duration;

    if (progressCb_)
      progressCb_(0.2f, "Audio loaded, starting inference...");

    // Stage 2: Run ONNX inference (or fallback)
    runInference(audio, result);
    if (!result.success())
      return result;

    // Stage 3: Extract pitch contour
    extractPitchContour(audio, result);

    // Stage 4: Post-process
    postProcessNotes(result);

    if (progressCb_)
      progressCb_(1.0f, "Transcription complete.");

    return result;
  }

  // ========================================================================
  // Public API: transcribe from buffer
  // ========================================================================

  TranscriptionResult AudioTranscriber::transcribeBuffer(
      const float *samples, int numSamples, int sampleRate)
  {
    TranscriptionResult result;
    result.sampleRate = sampleRate;
    result.durationSec = static_cast<double>(numSamples) /
                         static_cast<double>(sampleRate);

    if (!isModelLoaded())
    {
      result.errorMessage = "Model not loaded. Call loadModel() first.";
      return result;
    }

    // Copy and resample if needed
    std::vector<float> audio(samples, samples + numSamples);

    if (sampleRate != config_.modelSampleRate && config_.modelSampleRate > 0)
    {
      double ratio = static_cast<double>(config_.modelSampleRate) /
                     static_cast<double>(sampleRate);
      auto newSize = static_cast<size_t>(
          static_cast<double>(audio.size()) * ratio);
      std::vector<float> resampled(newSize);
      for (size_t i = 0; i < newSize; ++i)
      {
        double srcPos = static_cast<double>(i) / ratio;
        auto idx = static_cast<size_t>(srcPos);
        float frac = static_cast<float>(srcPos - static_cast<double>(idx));
        if (idx + 1 < audio.size())
          resampled[i] = audio[idx] * (1.0f - frac) +
                         audio[idx + 1] * frac;
        else if (idx < audio.size())
          resampled[i] = audio[idx];
      }
      audio = std::move(resampled);
      result.sampleRate = config_.modelSampleRate;
    }

    runInference(audio, result);
    if (!result.success())
      return result;

    extractPitchContour(audio, result);
    postProcessNotes(result);

    return result;
  }

} // namespace samvad::transcription
