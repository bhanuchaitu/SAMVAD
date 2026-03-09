// ============================================================================
// SAMVAD — MicrotonalAnalyzer Implementation (Phase 4 — Stage 3)
// Indian Brain overlay: shruti mapping + gamaka detection + raga timeline.
// ============================================================================

#include "samvad/transcription/MicrotonalAnalyzer.h"
#include "samvad/indian/RagaDetector.h"
#include "samvad/indian/GamakaDetector.h"
#include "samvad/indian/SwaraMapper.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace samvad::transcription
{

  // ========================================================================
  // Impl
  // ========================================================================

  class MicrotonalAnalyzer::Impl
  {
  public:
    std::unique_ptr<RagaDetector> ragaDetector;
    std::unique_ptr<GamakaDetector> gamakaDetector;
    std::unique_ptr<SwaraMapper> swaraMapper;

    void init(const MicrotonalConfig &config)
    {
      RagaDetectorConfig ragaCfg;
      ragaCfg.tonicPitchClass = config.tonic;
      ragaCfg.tonicFrequency = config.tonicFrequency;
      ragaCfg.enableGamakaDetection = config.enableGamakaDetection;
      ragaCfg.maxCandidates = config.maxRagaCandidates;
      ragaDetector = std::make_unique<RagaDetector>(ragaCfg);

      gamakaDetector = std::make_unique<GamakaDetector>();
      swaraMapper = std::make_unique<SwaraMapper>(config.tonic);
    }
  };

  // ========================================================================
  // Construction / destruction
  // ========================================================================

  MicrotonalAnalyzer::MicrotonalAnalyzer()
      : pImpl_(std::make_unique<Impl>())
  {
  }

  MicrotonalAnalyzer::~MicrotonalAnalyzer() = default;

  MicrotonalAnalyzer::MicrotonalAnalyzer(MicrotonalAnalyzer &&) noexcept = default;
  MicrotonalAnalyzer &MicrotonalAnalyzer::operator=(MicrotonalAnalyzer &&) noexcept = default;

  void MicrotonalAnalyzer::configure(const MicrotonalConfig &config)
  {
    config_ = config;
    pImpl_->init(config);
  }

  // ========================================================================
  // Map a single transcribed note to microtonal context
  // ========================================================================

  MicrotonalNote MicrotonalAnalyzer::mapNote(const TranscribedNote &note) const
  {
    MicrotonalNote mn;
    mn.pitchMidi = note.pitchMidi;
    mn.startSec = note.startSec;
    mn.endSec = note.endSec;
    mn.velocity = note.velocity;
    mn.pitchBendCents = note.pitchBendCents;

    if (pImpl_->swaraMapper && config_.enableShrutiMapping)
    {
      auto pc = static_cast<PitchClass>(note.pitchMidi % 12);
      auto sws = pImpl_->swaraMapper->fromPitchClassWithBend(
          pc, note.pitchBendCents);
      mn.swara = sws.swara;
      mn.centsFromSa = sws.cents;
      mn.shrutiName = swaraName(sws.swara);
    }
    else
    {
      mn.swara = static_cast<Swara>(note.pitchMidi % 12);
      mn.centsFromSa = 0.0f;
    }

    return mn;
  }

  // ========================================================================
  // Convert transcribed notes to NoteEvents
  // ========================================================================

  std::vector<NoteEvent> MicrotonalAnalyzer::toNoteEvents(
      const std::vector<TranscribedNote> &notes) const
  {
    std::vector<NoteEvent> events;
    events.reserve(notes.size() * 2); // note-on + note-off

    for (const auto &n : notes)
    {
      NoteEvent on;
      on.note = static_cast<uint8_t>(std::clamp(n.pitchMidi, 0, 127));
      on.velocity = static_cast<uint8_t>(
          std::clamp(static_cast<int>(n.velocity * 127.0f), 1, 127));
      on.isNoteOn = true;
      on.timestamp = n.startSec;
      on.channel = 0;
      events.push_back(on);

      NoteEvent off;
      off.note = on.note;
      off.velocity = 0;
      off.isNoteOn = false;
      off.timestamp = n.endSec;
      off.channel = 0;
      events.push_back(off);
    }

    // Sort by timestamp
    std::sort(events.begin(), events.end(),
              [](const NoteEvent &a, const NoteEvent &b)
              {
                return a.timestamp < b.timestamp;
              });

    return events;
  }

  // ========================================================================
  // Convert pitch contour to PitchBendEvents
  // ========================================================================

  std::vector<PitchBendEvent> MicrotonalAnalyzer::toPitchBendEvents(
      const std::vector<PitchContourPoint> &contour) const
  {
    std::vector<PitchBendEvent> events;
    events.reserve(contour.size());

    for (const auto &pt : contour)
    {
      if (std::abs(pt.centsFromNearest) > config_.pitchBendThreshold)
      {
        PitchBendEvent pb;
        pb.centsFromBase = pt.centsFromNearest;
        pb.timestamp = pt.timeSec;
        events.push_back(pb);
      }
    }

    return events;
  }

  // ========================================================================
  // Full analysis with contour
  // ========================================================================

  MicrotonalResult MicrotonalAnalyzer::analyze(
      const std::vector<TranscribedNote> &notes,
      const std::vector<PitchContourPoint> &contour)
  {
    MicrotonalResult result;

    if (!pImpl_->ragaDetector || !pImpl_->gamakaDetector || !pImpl_->swaraMapper)
    {
      // Auto-initialize with defaults if not configured
      configure(config_);
    }

    // Map each note to microtonal context
    result.notes.reserve(notes.size());
    for (const auto &n : notes)
    {
      result.notes.push_back(mapNote(n));
    }

    // Feed note events into RagaDetector
    auto noteEvents = toNoteEvents(notes);
    for (const auto &ev : noteEvents)
    {
      pImpl_->ragaDetector->processNote(ev);
      pImpl_->gamakaDetector->processNote(ev);
    }

    // Feed pitch-bend events
    if (!contour.empty() && config_.enableGamakaDetection)
    {
      auto bendEvents = toPitchBendEvents(contour);
      for (const auto &pb : bendEvents)
      {
        pImpl_->ragaDetector->processPitchBend(pb);
        pImpl_->gamakaDetector->processPitchBend(pb);
      }
    }

    // Detect raga
    auto ragaResult = pImpl_->ragaDetector->detect();
    if (!ragaResult.topCandidates.empty())
    {
      result.topRagaId = ragaResult.topRagaId;
      result.topRagaName = ragaResult.topRagaName;
      result.topRagaConfidence = ragaResult.topConfidence;

      // Build raga timeline (single segment for now)
      if (ragaResult.topConfidence > 0.0f && !notes.empty())
      {
        RagaShift shift;
        shift.startSec = notes.front().startSec;
        shift.endSec = notes.back().endSec;
        shift.ragaId = ragaResult.topRagaId;
        shift.ragaName = ragaResult.topRagaName;
        if (!ragaResult.topCandidates.empty())
          shift.thaat = ragaResult.topCandidates[0].thaat;
        shift.confidence = ragaResult.topConfidence;
        result.ragaTimeline.push_back(shift);
      }
    }

    // Collect gamakas
    result.gamakas = pImpl_->gamakaDetector->consume();

    // Annotate notes with gamaka info
    for (auto &mn : result.notes)
    {
      for (const auto &g : result.gamakas)
      {
        if (g.startTime >= mn.startSec &&
            g.startTime <= mn.endSec)
        {
          mn.gamakaType = g.type;
          mn.gamakaIntensity = g.intensity;
          break; // one gamaka per note for now
        }
      }
    }

    // Collect unique swaras
    std::set<Swara> uniqueSet;
    for (const auto &mn : result.notes)
      uniqueSet.insert(mn.swara);
    result.uniqueSwaras.assign(uniqueSet.begin(), uniqueSet.end());

    return result;
  }

  // ========================================================================
  // Analysis without contour
  // ========================================================================

  MicrotonalResult MicrotonalAnalyzer::analyze(
      const std::vector<TranscribedNote> &notes)
  {
    return analyze(notes, {});
  }

} // namespace samvad::transcription
