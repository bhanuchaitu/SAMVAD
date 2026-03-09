// ============================================================================
// MidiFileAnalyzer.cpp — SAMVAD Phase 3.1
// ============================================================================
#include "samvad/analysis/MidiFileAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <unordered_map>

// JUCE headers (available via juce::juce_audio_basics / juce_core)
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

// Phase 2 engines
#include "samvad/western/ChordDetector.h"
#include "samvad/western/KeyDetector.h"
#include "samvad/indian/RagaDetector.h"

namespace samvad::analysis
{

  // ============================================================================
  // Helpers
  // ============================================================================

  namespace
  {

    /// Convert a JUCE MidiFile tick number to seconds using a tempo map.
    /// The tempoMap must be sorted ascending by timeSec.
    double ticksToSec(juce::int64 tick,
                      int ppq,
                      const std::vector<TempoEvent> &tempoMap)
    {
      if (ppq <= 0)
        return 0.0;
      if (tempoMap.empty())
        return ticksToSec(tick, ppq, {TempoEvent{0.0, 120.0}});

      double prevBpm = tempoMap[0].bpm;

      // Approximate: walk the tempo map summing each constant-tempo segment
      // Note: after convertTimestampTicksToSeconds() timestamps are already in
      // seconds — this helper is used only for the raw-tick path if needed.
      double secPerTick = 60.0 / (prevBpm * ppq);
      return static_cast<double>(tick) * secPerTick;
    }

  } // namespace

  // ============================================================================
  // MidiFileAnalyzer
  // ============================================================================

  MidiFileAnalyzer::MidiFileAnalyzer() = default;

  void MidiFileAnalyzer::setProgressCallback(ProgressCallback cb)
  {
    progressCb_ = std::move(cb);
  }

  void MidiFileAnalyzer::reportProgress(float p, const std::string &stage) const
  {
    if (progressCb_)
      progressCb_(p, stage);
  }

  // ----------------------------------------------------------------------------
  MidiAnalysisResult MidiFileAnalyzer::analyze(const std::string &filePath)
  {
    MidiAnalysisResult result;
    result.filePath = filePath;

    reportProgress(0.0f, "Opening file");

    // ------------------------------------------------------------------
    // 1. Load MIDI file via JUCE
    // ------------------------------------------------------------------
    juce::File juceFile = juce::File(juce::String(filePath.c_str()));
    juce::FileInputStream stream(juceFile);

    if (!stream.openedOk())
    {
      result.errorMessage = "Cannot open file: " + filePath;
      return result;
    }

    juce::MidiFile midiFile;
    if (!midiFile.readFrom(stream))
    {
      result.errorMessage = "Failed to parse MIDI file: " + filePath;
      return result;
    }

    // Convert timestamps to seconds using embedded tempo events
    midiFile.convertTimestampTicksToSeconds();

    const int ppq = midiFile.getTimeFormat();
    result.trackCount = midiFile.getNumTracks();

    reportProgress(0.10f, "Extracting tempo map");

    // ------------------------------------------------------------------
    // 2. Extract tempo and time-signature meta events from track 0
    // ------------------------------------------------------------------
    for (int t = 0; t < midiFile.getNumTracks(); ++t)
    {
      const juce::MidiMessageSequence *seq = midiFile.getTrack(t);
      if (!seq)
        continue;

      for (int e = 0; e < seq->getNumEvents(); ++e)
      {
        const auto &msg = seq->getEventPointer(e)->message;

        if (msg.isTempoMetaEvent())
        {
          double spqb = msg.getTempoSecondsPerQuarterNote();
          double bpm = (spqb > 0.0) ? (60.0 / spqb) : 120.0;
          result.tempoMap.push_back({msg.getTimeStamp(), bpm});
        }
        else if (msg.isTimeSignatureMetaEvent())
        {
          int num, den;
          msg.getTimeSignatureInfo(num, den);
          result.timeSignatures.push_back(
              {msg.getTimeStamp(), num, den});
        }
      }
    }

    // Default tempo if none found
    if (result.tempoMap.empty())
      result.tempoMap.push_back({0.0, 120.0});

    // Sort both by time
    auto byTime = [](const auto &a, const auto &b)
    { return a.timeSec < b.timeSec; };
    std::sort(result.tempoMap.begin(), result.tempoMap.end(), byTime);
    std::sort(result.timeSignatures.begin(), result.timeSignatures.end(), byTime);

    // Average BPM
    double bpmSum = 0.0;
    for (const auto &te : result.tempoMap)
      bpmSum += te.bpm;
    result.avgBpm = bpmSum / static_cast<double>(result.tempoMap.size());

    reportProgress(0.20f, "Extracting notes");

    // ------------------------------------------------------------------
    // 3. Extract all note-on/off pairs
    // ------------------------------------------------------------------
    for (int t = 0; t < midiFile.getNumTracks(); ++t)
    {
      const juce::MidiMessageSequence *seq = midiFile.getTrack(t);
      if (!seq)
        continue;

      for (int e = 0; e < seq->getNumEvents(); ++e)
      {
        const auto *holder = seq->getEventPointer(e);
        if (!holder)
          continue;

        const auto &msg = holder->message;
        if (!msg.isNoteOn(true))
          continue; // true = include velocity-0

        double start = msg.getTimeStamp();
        double end = holder->noteOffObject
                         ? holder->noteOffObject->message.getTimeStamp()
                         : start + 0.25;

        double dur = end - start;
        if (dur < minNoteDurSec_)
          continue;

        result.notes.push_back({msg.getNoteNumber(),
                                start,
                                dur,
                                msg.getVelocity(),
                                msg.getChannel() - 1, // JUCE is 1-based
                                t});
      }
    }

    result.noteCount = static_cast<int>(result.notes.size());

    // Duration = latest note-off
    if (!result.notes.empty())
    {
      for (const auto &n : result.notes)
        result.durationSec = std::max(result.durationSec,
                                      n.startSec + n.durationSec);
    }

    reportProgress(0.35f, "Building beat grid");

    // ------------------------------------------------------------------
    // 4. Build beat grid
    // ------------------------------------------------------------------
    {
      int num = 4, den = 4;
      if (!result.timeSignatures.empty())
      {
        num = result.timeSignatures[0].numerator;
        den = result.timeSignatures[0].denominator;
      }

      double bpm = result.avgBpm;
      double beatSec = 60.0 / bpm;
      int bar = 0;
      int beat = 0;

      for (double t = 0.0; t < result.durationSec; t += beatSec)
      {
        result.beats.push_back({t, beat, bar});
        ++beat;
        if (beat >= num)
        {
          beat = 0;
          ++bar;
        }
      }
    }

    reportProgress(0.50f, "Detecting chords");

    // ------------------------------------------------------------------
    // 5. Build chord timeline
    // ------------------------------------------------------------------
    result.chordTimeline = buildChordTimeline(result.notes, result.durationSec);

    reportProgress(0.70f, "Detecting ragas");

    // ------------------------------------------------------------------
    // 6. Build raga timeline
    // ------------------------------------------------------------------
    result.ragaTimeline = buildRagaTimeline(result.notes, result.durationSec);

    reportProgress(0.90f, "Global key detection");

    // ------------------------------------------------------------------
    // 7. Global key detection
    // ------------------------------------------------------------------
    estimateGlobalKey(result);

    reportProgress(1.0f, "Done");
    return result;
  }

  // ----------------------------------------------------------------------------
  // buildChordTimeline
  // ----------------------------------------------------------------------------
  std::vector<TimedChordResult>
  MidiFileAnalyzer::buildChordTimeline(const std::vector<MidiNote> &notes,
                                       double durationSec) const
  {
    std::vector<TimedChordResult> timeline;
    if (notes.empty() || durationSec <= 0.0)
      return timeline;

    // Build a tiny chord detector
    ChordDetector detector;

    for (double start = 0.0; start < durationSec; start += chordWindowSec_)
    {
      double end = start + chordWindowSec_;

      // Collect MIDI notes active during [start, end)
      std::vector<uint8_t> midiNotes;
      for (const auto &n : notes)
      {
        if (n.startSec < end && (n.startSec + n.durationSec) > start)
          midiNotes.push_back(static_cast<uint8_t>(n.pitchMidi));
      }

      if (midiNotes.empty())
        continue;

      // Deduplicate
      std::sort(midiNotes.begin(), midiNotes.end());
      midiNotes.erase(std::unique(midiNotes.begin(), midiNotes.end()),
                      midiNotes.end());

      PitchClassSet pcs;
      for (uint8_t m : midiNotes)
        pcs.set(static_cast<PitchClass>(m % 12));
      Chord chord = detector.detect(pcs);

      TimedChordResult tcr;
      tcr.startSec = start;
      tcr.endSec = end;
      tcr.chord = chord;
      tcr.confidence = chord.confidence;

      timeline.push_back(std::move(tcr));
    }

    return timeline;
  }

  // ----------------------------------------------------------------------------
  // buildRagaTimeline
  // ----------------------------------------------------------------------------
  std::vector<TimedRagaResult>
  MidiFileAnalyzer::buildRagaTimeline(const std::vector<MidiNote> &notes,
                                      double durationSec) const
  {
    std::vector<TimedRagaResult> timeline;
    if (notes.empty() || durationSec <= 0.0)
      return timeline;

    RagaDetector detector;
    detector.setTonic(static_cast<PitchClass>(tonicMidi_ % 12));

    for (double start = 0.0; start < durationSec; start += ragaWindowSec_)
    {
      double end = start + ragaWindowSec_;

      // Feed notes in this window into the raga detector
      detector.reset();

      for (const auto &n : notes)
      {
        if (n.startSec >= start && n.startSec < end)
        {
          NoteEvent ne;
          ne.note = static_cast<uint8_t>(n.pitchMidi);
          ne.velocity = static_cast<uint8_t>(n.velocity);
          ne.timestamp = n.startSec - start;
          ne.isNoteOn = true;
          detector.processNote(ne);
        }
      }

      RagaDetectionResult raga = detector.detect_legacy();
      if (raga.candidates.empty())
        continue;

      TimedRagaResult trr;
      trr.startSec = start;
      trr.endSec = end;
      trr.raga = raga;
      trr.confidence = raga.candidates[0].confidence;

      timeline.push_back(std::move(trr));
    }

    return timeline;
  }

  // ----------------------------------------------------------------------------
  // estimateGlobalKey
  // ----------------------------------------------------------------------------
  void MidiFileAnalyzer::estimateGlobalKey(MidiAnalysisResult &result) const
  {
    // Build pitch-class duration histogram
    std::array<double, 12> pcDur{};
    for (const auto &n : result.notes)
    {
      int pc = n.pitchMidi % 12;
      pcDur[static_cast<size_t>(pc)] += n.durationSec;
    }

    KeyDetector kd;
    std::array<float, 12> pcDurF{};
    for (size_t i = 0; i < 12; ++i)
      pcDurF[i] = static_cast<float>(pcDur[i]);
    auto kr = kd.detect(pcDurF);

    result.estimatedKeyRoot = static_cast<int>(kr.root);
    result.estimatedMinor = kr.isMinor;
    result.estimatedKeyName = kr.name;
  }

} // namespace samvad::analysis
