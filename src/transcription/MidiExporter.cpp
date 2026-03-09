// ============================================================================
// SAMVAD — MidiExporter Implementation (Phase 4 — Data Export)
// Writes MIDI files from transcribed notes using JUCE MidiFile API.
// ============================================================================

#include "samvad/transcription/MidiExporter.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

namespace samvad::transcription
{

  MidiExporter::MidiExporter() = default;
  MidiExporter::~MidiExporter() = default;

  void MidiExporter::configure(const MidiExportConfig &config)
  {
    config_ = config;
  }

  // ========================================================================
  // Helpers
  // ========================================================================

  int MidiExporter::secondsToTicks(double seconds, double bpm) const
  {
    double ticksPerSecond = (config_.ticksPerQuarterNote * bpm) / 60.0;
    return static_cast<int>(std::round(seconds * ticksPerSecond));
  }

  int MidiExporter::centsToMidiPitchWheel(float cents) const
  {
    // MIDI pitch wheel: 0-16383, center = 8192
    // Range is +/- pitchBendRangeSemitones semitones = +/- (range * 100) cents
    float rangeCents = static_cast<float>(
        config_.pitchBendRangeSemitones * 100);
    float normalized = std::clamp(cents / rangeCents, -1.0f, 1.0f);
    return static_cast<int>(std::round(8192.0f + normalized * 8191.0f));
  }

  // ========================================================================
  // Export: notes only
  // ========================================================================

  bool MidiExporter::exportToFile(const std::string &outputPath,
                                  const std::vector<TranscribedNote> &notes,
                                  double bpm)
  {
    return exportToFile(outputPath, notes, {}, bpm);
  }

  // ========================================================================
  // Export: notes + chords
  // ========================================================================

  bool MidiExporter::exportToFile(const std::string &outputPath,
                                  const std::vector<TranscribedNote> &notes,
                                  const std::vector<HarmonicSlice> &chords,
                                  double bpm)
  {
    if (bpm <= 0.0)
      bpm = config_.defaultBpm;

    try
    {
      juce::MidiFile midiFile;
      midiFile.setTicksPerQuarterNote(config_.ticksPerQuarterNote);

      // Track 0: Tempo map
      if (config_.includeTempoTrack)
      {
        juce::MidiMessageSequence tempoTrack;

        // Track name
        tempoTrack.addEvent(
            juce::MidiMessage::textMetaEvent(3, "SAMVAD Tempo Map"), 0);

        // Set tempo
        int microsecondsPerBeat = static_cast<int>(
            std::round(60000000.0 / bpm));
        auto tempoMsg = juce::MidiMessage::tempoMetaEvent(
            microsecondsPerBeat);
        tempoTrack.addEvent(tempoMsg, 0);

        // Time signature (4/4 default)
        auto timeSigMsg = juce::MidiMessage::timeSignatureMetaEvent(
            4, 2); // 4/4 = numerator 4, denominator power 2
        tempoTrack.addEvent(timeSigMsg, 0);

        midiFile.addTrack(tempoTrack);
      }

      // Track 1: Notes
      {
        juce::MidiMessageSequence noteTrack;

        // Track name
        noteTrack.addEvent(
            juce::MidiMessage::textMetaEvent(
                3, config_.trackName),
            0);

        for (const auto &note : notes)
        {
          if (note.velocity < config_.minVelocity)
            continue;

          int startTick = secondsToTicks(note.startSec, bpm);
          int endTick = secondsToTicks(note.endSec, bpm);
          int midiNote = std::clamp(note.pitchMidi, 0, 127);
          int velocity = std::clamp(
              static_cast<int>(note.velocity * 127.0f), 1, 127);
          int channel = 1; // MIDI channel 1

          // Note on
          auto noteOn = juce::MidiMessage::noteOn(
              channel, midiNote, static_cast<uint8_t>(velocity));
          noteTrack.addEvent(noteOn, startTick);

          // Pitch bend (if significant)
          if (config_.includePitchBend && note.hasPitchBend)
          {
            int pitchWheel = centsToMidiPitchWheel(
                note.pitchBendCents);
            auto bendMsg = juce::MidiMessage::pitchWheel(
                channel, pitchWheel);
            noteTrack.addEvent(bendMsg, startTick);

            // Reset pitch bend at note end
            auto resetBend = juce::MidiMessage::pitchWheel(
                channel, 8192);
            noteTrack.addEvent(resetBend, endTick);
          }

          // Note off
          auto noteOff = juce::MidiMessage::noteOff(
              channel, midiNote);
          noteTrack.addEvent(noteOff, endTick);
        }

        noteTrack.sort();
        noteTrack.updateMatchedPairs();
        midiFile.addTrack(noteTrack);
      }

      // Track 2: Chord markers (as text events)
      if (config_.includeChordTrack && !chords.empty())
      {
        juce::MidiMessageSequence chordTrack;

        chordTrack.addEvent(
            juce::MidiMessage::textMetaEvent(3, "SAMVAD Chords"), 0);

        for (const auto &slice : chords)
        {
          if (slice.chord.isValid())
          {
            int tick = secondsToTicks(slice.startSec, bpm);
            // Use text meta event type 1 (text) for chord name
            auto textMsg = juce::MidiMessage::textMetaEvent(
                1, slice.chord.name());
            chordTrack.addEvent(textMsg, tick);
          }
        }

        chordTrack.sort();
        midiFile.addTrack(chordTrack);
      }

      // Write to file
      juce::File outFile(outputPath);
      outFile.deleteFile();
      auto stream = outFile.createOutputStream();
      if (!stream)
      {
        lastError_ = "Could not create output file: " + outputPath;
        return false;
      }

      midiFile.writeTo(*stream);
      return true;
    }
    catch (const std::exception &e)
    {
      lastError_ = std::string("MIDI export failed: ") + e.what();
      return false;
    }
  }

  // ========================================================================
  // Export: notes + chords + tempo events
  // ========================================================================

  bool MidiExporter::exportToFile(
      const std::string &outputPath,
      const std::vector<TranscribedNote> &notes,
      const std::vector<HarmonicSlice> &chords,
      const std::vector<analysis::TempoEvent> &tempoEvents)
  {
    double bpm = config_.defaultBpm;
    if (!tempoEvents.empty())
      bpm = tempoEvents[0].bpm;

    // For now, use the first tempo. Multi-tempo support can be added later.
    return exportToFile(outputPath, notes, chords, bpm);
  }

} // namespace samvad::transcription
