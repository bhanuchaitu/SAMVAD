// ============================================================================
// SAMVAD — TimelineView Implementation (Phase 4: DAW-Style Timeline UI)
// Three lanes: Structural | Chord+Raga | Piano Roll (notes + pitch contour)
// ============================================================================

#include "samvad/ui/TimelineView.h"
#include "samvad/analysis/StructuralAnalyzer.h"

#include <algorithm>
#include <cmath>

namespace samvad::ui
{

  using namespace juce;

  // ========================================================================
  // Construction / destruction
  // ========================================================================

  TimelineView::TimelineView()
  {
    hScrollBar_ = std::make_unique<ScrollBar>(false /*horizontal*/);
    hScrollBar_->setRangeLimits(0.0, 1.0);
    hScrollBar_->addListener(this);
    addAndMakeVisible(*hScrollBar_);
  }

  TimelineView::~TimelineView()
  {
    hScrollBar_->removeListener(this);
  }

  // ========================================================================
  // Data loading
  // ========================================================================

  void TimelineView::setAnalysisData(
      const transcription::FullAnalysisData &data)
  {
    structure_ = data.structure;
    chordSlices_ = data.chordSlices;
    ragaShifts_ = data.ragaTimeline;
    notes_ = data.notes;
    contour_ = data.contour;
    microtonalNotes_ = data.microtonalNotes;
    totalDurationSec_ = data.durationSec;
    beats_.clear();

    // Update scroll bar range
    if (totalDurationSec_ > 0.0)
    {
      hScrollBar_->setRangeLimits(0.0, totalDurationSec_);
      double visibleSec =
          static_cast<double>(getWidth()) / config_.pixelsPerSecond;
      hScrollBar_->setCurrentRange(config_.viewStartSec, visibleSec);
    }

    repaint();
  }

  void TimelineView::setPipelineResult(
      const transcription::PipelineResult &result)
  {
    setAnalysisData(result.transcription.success()
                    ? [&]() -> transcription::FullAnalysisData
                    {
                              transcription::FullAnalysisData d;
                              d.notes = result.transcription.notes;
                              d.contour = result.transcription.contour;
                              d.chordSlices = result.harmonicBed.slices;
                              d.microtonalNotes = result.microtonal.notes;
                              d.ragaTimeline = result.microtonal.ragaTimeline;
                              d.structure = result.structure;
                              d.durationSec = result.transcription.durationSec;
                              return d; }()
                    : transcription::FullAnalysisData{});
  }

  // ========================================================================
  // Configuration + zoom / scroll
  // ========================================================================

  void TimelineView::setConfig(const TimelineConfig &config)
  {
    config_ = config;
    repaint();
  }

  void TimelineView::setPlayheadPosition(double seconds)
  {
    playheadSec_ = seconds;
    repaint();
  }

  void TimelineView::zoomToFit()
  {
    if (totalDurationSec_ > 0.0 && getWidth() > 0)
    {
      config_.pixelsPerSecond =
          static_cast<double>(getWidth()) / totalDurationSec_;
      config_.viewStartSec = 0.0;
      repaint();
    }
  }

  void TimelineView::zoomIn()
  {
    config_.pixelsPerSecond = std::min(config_.pixelsPerSecond * 1.5, 2000.0);
    repaint();
  }

  void TimelineView::zoomOut()
  {
    config_.pixelsPerSecond = std::max(config_.pixelsPerSecond / 1.5, 10.0);
    repaint();
  }

  void TimelineView::scrollTo(double seconds)
  {
    config_.viewStartSec = std::max(0.0, seconds);
    hScrollBar_->setCurrentRangeStart(config_.viewStartSec);
    repaint();
  }

  // ========================================================================
  // Coordinate helpers
  // ========================================================================

  float TimelineView::timeToX(double timeSec) const
  {
    return static_cast<float>(
        (timeSec - config_.viewStartSec) * config_.pixelsPerSecond);
  }

  double TimelineView::xToTime(float x) const
  {
    return config_.viewStartSec +
           static_cast<double>(x) / config_.pixelsPerSecond;
  }

  float TimelineView::midiToY(int midiNote,
                              juce::Rectangle<int> area) const
  {
    int range = config_.highestMidi - config_.lowestMidi;
    if (range <= 0)
      return static_cast<float>(area.getY());
    float normalized = 1.0f - static_cast<float>(midiNote - config_.lowestMidi) /
                                  static_cast<float>(range);
    return static_cast<float>(area.getY()) +
           normalized * static_cast<float>(area.getHeight());
  }

  // ========================================================================
  // resized
  // ========================================================================

  void TimelineView::resized()
  {
    int scrollH = 14;
    hScrollBar_->setBounds(0,
                           getHeight() - scrollH,
                           getWidth(),
                           scrollH);

    if (totalDurationSec_ > 0.0)
    {
      double visibleSec =
          static_cast<double>(getWidth()) / config_.pixelsPerSecond;
      hScrollBar_->setRangeLimits(0.0, totalDurationSec_);
      hScrollBar_->setCurrentRange(config_.viewStartSec, visibleSec);
    }
  }

  // ========================================================================
  // paint — master layout
  // ========================================================================

  void TimelineView::paint(Graphics &g)
  {
    g.fillAll(config_.backgroundColour);

    int scrollH = 14;
    int y = 0;
    int w = getWidth();
    int contentH = getHeight() - scrollH;

    // --- Structural lane ---
    auto structArea = Rectangle<int>(
        0, y, w, static_cast<int>(config_.structuralLaneHeight));
    paintStructuralLane(g, structArea);
    y += static_cast<int>(config_.structuralLaneHeight);

    // Lane separator
    g.setColour(config_.gridColour);
    g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));

    // --- Chord / Raga lane ---
    auto chordArea = Rectangle<int>(
        0, y, w, static_cast<int>(config_.chordLaneHeight));
    paintChordLane(g, chordArea);
    y += static_cast<int>(config_.chordLaneHeight);

    // Lane separator
    g.drawHorizontalLine(y, 0.0f, static_cast<float>(w));

    // --- Beat grid (behind piano roll) ---
    int pianoH = contentH - y;
    auto pianoArea = Rectangle<int>(0, y, w, std::max(pianoH, 0));

    if (config_.showBeatGrid)
      paintBeatGrid(g, pianoArea);

    // --- Piano Roll ---
    paintPianoRoll(g, pianoArea);

    // --- Pitch contour (over piano roll) ---
    if (config_.showPitchContour)
      paintPitchContour(g, pianoArea);

    // --- Gamaka markers (over piano roll) ---
    if (config_.showGamakaMarkers)
      paintGamakaMarkers(g, pianoArea);

    // --- Playhead (topmost) ---
    paintPlayhead(g, Rectangle<int>(0, 0, w, contentH));
  }

  // ========================================================================
  // Structural lane
  // ========================================================================

  void TimelineView::paintStructuralLane(Graphics &g,
                                         juce::Rectangle<int> area)
  {
    // Background
    g.setColour(config_.backgroundColour.darker(0.3f));
    g.fillRect(area);

    // Label
    g.setColour(config_.structuralColour.withAlpha(0.6f));
    g.setFont(Font(10.0f));
    g.drawText("STRUCTURE", area.removeFromLeft(72), Justification::centredLeft);

    if (structure_.empty())
      return;

    // Assign alternating shades
    const std::array<float, 4> brightnesses = {0.3f, 0.5f, 0.4f, 0.6f};

    for (size_t i = 0; i < structure_.size(); ++i)
    {
      const auto &seg = structure_[i];
      float x1 = timeToX(seg.startSec);
      float x2 = timeToX(seg.endSec);
      float w = x2 - x1;
      if (w < 2.0f)
        continue;

      auto col = config_.structuralColour.withBrightness(
          brightnesses[i % brightnesses.size()]);
      g.setColour(col.withAlpha(0.7f));
      g.fillRect(Rectangle<float>(x1, static_cast<float>(area.getY()),
                                  w, static_cast<float>(area.getHeight())));

      // Label
      g.setColour(Colours::white.withAlpha(0.9f));
      g.setFont(Font(9.0f, Font::bold));
      g.drawText(seg.labelStr,
                 Rectangle<float>(x1 + 2, static_cast<float>(area.getY()),
                                  w - 4,
                                  static_cast<float>(area.getHeight())),
                 Justification::centredLeft, true);
    }
  }

  // ========================================================================
  // Chord / Raga lane
  // ========================================================================

  void TimelineView::paintChordLane(Graphics &g,
                                    juce::Rectangle<int> area)
  {
    // Background
    g.setColour(config_.backgroundColour.darker(0.2f));
    g.fillRect(area);

    g.setColour(config_.chordColour.withAlpha(0.5f));
    g.setFont(Font(10.0f));
    g.drawText("CHORDS / RAGA", area.removeFromLeft(90),
               Justification::centredLeft);

    int laneTop = area.getY();
    int laneH = area.getHeight();
    int chordH = laneH / 2;
    int ragaH = laneH - chordH;

    // Chord blocks (top half of lane)
    std::string prevChord;
    for (const auto &slice : chordSlices_)
    {
      if (!slice.chord.isValid())
        continue;
      std::string cname = slice.chord.name();
      if (cname == prevChord)
        continue; // deduplicate same chord
      prevChord = cname;

      float x1 = timeToX(slice.startSec);
      float x2 = timeToX(slice.endSec);
      float bw = std::max(x2 - x1, 1.0f);

      g.setColour(config_.chordColour.withAlpha(0.65f));
      g.fillRect(Rectangle<float>(
          x1, static_cast<float>(laneTop),
          bw, static_cast<float>(chordH) - 1.0f));

      // Chord name
      if (bw > 30.0f)
      {
        g.setColour(Colours::black.withAlpha(0.9f));
        g.setFont(Font(10.0f, Font::bold));
        g.drawText(cname,
                   Rectangle<float>(x1 + 2,
                                    static_cast<float>(laneTop),
                                    bw - 4,
                                    static_cast<float>(chordH) - 1.0f),
                   Justification::centredLeft, true);
      }
    }

    // Raga blocks (bottom half of lane)
    for (const auto &shift : ragaShifts_)
    {
      float x1 = timeToX(shift.startSec);
      float x2 = timeToX(shift.endSec);
      float bw = std::max(x2 - x1, 1.0f);

      g.setColour(config_.ragaColour.withAlpha(0.65f));
      g.fillRect(Rectangle<float>(
          x1, static_cast<float>(laneTop + chordH),
          bw, static_cast<float>(ragaH) - 1.0f));

      if (bw > 40.0f)
      {
        g.setColour(Colours::black.withAlpha(0.9f));
        g.setFont(Font(9.0f, Font::italic));
        g.drawText(shift.ragaName,
                   Rectangle<float>(x1 + 2,
                                    static_cast<float>(laneTop + chordH),
                                    bw - 4,
                                    static_cast<float>(ragaH) - 1.0f),
                   Justification::centredLeft, true);
      }
    }
  }

  // ========================================================================
  // Beat grid
  // ========================================================================

  void TimelineView::paintBeatGrid(Graphics &g,
                                   juce::Rectangle<int> area)
  {
    // Time ruler: draw a line every second (or every beat if beats_ present)
    g.setColour(config_.gridColour);
    float start = static_cast<float>(
        std::floor(config_.viewStartSec));
    float end = static_cast<float>(
        config_.viewStartSec +
        static_cast<double>(getWidth()) / config_.pixelsPerSecond + 1.0);

    for (float t = start; t < end; t += 1.0f)
    {
      float x = timeToX(static_cast<double>(t));
      g.drawVerticalLine(static_cast<int>(x),
                         static_cast<float>(area.getY()),
                         static_cast<float>(area.getBottom()));
    }

    // Tick labels every 2 seconds
    g.setFont(Font(8.0f));
    g.setColour(Colours::white.withAlpha(0.4f));
    for (float t = start; t < end; t += 2.0f)
    {
      float x = timeToX(static_cast<double>(t));
      int mins = static_cast<int>(t) / 60;
      int secs = static_cast<int>(t) % 60;
      String label = String::formatted("%d:%02d", mins, secs);
      g.drawText(label,
                 Rectangle<float>(x + 2, static_cast<float>(area.getY()),
                                  40.0f, 12.0f),
                 Justification::centredLeft);
    }
  }

  // ========================================================================
  // Piano roll
  // ========================================================================

  void TimelineView::paintPianoRoll(Graphics &g,
                                    juce::Rectangle<int> area)
  {
    // Draw horizontal pitch lines
    for (int midi = config_.lowestMidi; midi <= config_.highestMidi; ++midi)
    {
      float y = midiToY(midi, area);
      // Black key lines
      int pc = midi % 12;
      if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10)
        g.setColour(config_.gridColour.withAlpha(0.25f));
      else
        g.setColour(config_.gridColour.withAlpha(0.1f));
      g.drawHorizontalLine(static_cast<int>(y), 0.0f,
                           static_cast<float>(area.getWidth()));

      // C lines are brighter
      if (pc == 0)
      {
        g.setColour(config_.gridColour.withAlpha(0.5f));
        g.drawHorizontalLine(static_cast<int>(y), 0.0f,
                             static_cast<float>(area.getWidth()));
      }
    }

    // Note blocks
    const float kNoteHeight = static_cast<float>(area.getHeight()) /
                              static_cast<float>(
                                  config_.highestMidi - config_.lowestMidi + 1);

    for (const auto &note : notes_)
    {
      if (note.pitchMidi < config_.lowestMidi ||
          note.pitchMidi > config_.highestMidi)
        continue;

      float x = timeToX(note.startSec);
      float xEnd = timeToX(note.endSec);
      float noteW = std::max(xEnd - x, 2.0f);
      float y = midiToY(note.pitchMidi, area);

      // Color by velocity
      float bright = 0.4f + note.velocity * 0.6f;
      g.setColour(config_.noteColour.withBrightness(bright));
      g.fillRect(Rectangle<float>(
          x, y - kNoteHeight + 1.0f,
          noteW, kNoteHeight - 1.0f));

      // Border
      g.setColour(config_.noteColour.darker(0.4f));
      g.drawRect(Rectangle<float>(
                     x, y - kNoteHeight + 1.0f,
                     noteW, kNoteHeight - 1.0f),
                 0.5f);
    }
  }

  // ========================================================================
  // Pitch contour overlay
  // ========================================================================

  void TimelineView::paintPitchContour(Graphics &g,
                                       juce::Rectangle<int> area)
  {
    if (contour_.size() < 2)
      return;

    Path path;
    bool first = true;

    for (const auto &pt : contour_)
    {
      if (pt.confidence < 0.3f)
      {
        first = true;
        continue;
      }
      if (pt.frequencyHz < 20.0f)
      {
        first = true;
        continue;
      }

      // Continuous MIDI pitch from frequency
      float midiCont = 69.0f +
                       12.0f * std::log2(pt.frequencyHz / 440.0f);
      if (midiCont < static_cast<float>(config_.lowestMidi) ||
          midiCont > static_cast<float>(config_.highestMidi))
      {
        first = true;
        continue;
      }

      float x = timeToX(pt.timeSec);
      // Interpolate y from continuous MIDI pitch
      float y = midiToY(static_cast<int>(std::round(midiCont)), area) +
                (midiCont - std::round(midiCont)) *
                    (-static_cast<float>(area.getHeight()) /
                     static_cast<float>(
                         config_.highestMidi - config_.lowestMidi + 1));

      if (first)
      {
        path.startNewSubPath(x, y);
        first = false;
      }
      else
      {
        path.lineTo(x, y);
      }
    }

    g.setColour(config_.pitchContourColour.withAlpha(0.8f));
    g.strokePath(path, PathStrokeType(1.5f));
  }

  // ========================================================================
  // Gamaka markers
  // ========================================================================

  void TimelineView::paintGamakaMarkers(Graphics &g,
                                        juce::Rectangle<int> area)
  {
    for (const auto &mn : microtonalNotes_)
    {
      if (mn.gamakaType == GamakaType::None)
        continue;
      if (mn.pitchMidi < config_.lowestMidi ||
          mn.pitchMidi > config_.highestMidi)
        continue;

      float x = timeToX(mn.startSec);
      float y = midiToY(mn.pitchMidi, area);

      // Small colored diamond marker
      const float size = 4.0f;
      Path diamond;
      diamond.addTriangle(x, y - size, x + size, y, x, y + size);
      diamond.addTriangle(x, y - size, x - size, y, x, y + size);

      g.setColour(Colour(0xFFFF6B6B).withAlpha(0.85f));
      g.fillPath(diamond);

      // Gamaka type label next to marker
      if (static_cast<int>(timeToX(mn.endSec) - x) > 30)
      {
        g.setFont(Font(7.5f));
        g.setColour(Colours::white.withAlpha(0.8f));
        g.drawText(gamakaTypeName(mn.gamakaType),
                   Rectangle<float>(x + size + 2, y - 7.0f,
                                    50.0f, 14.0f),
                   Justification::centredLeft);
      }
    }
  }

  // ========================================================================
  // Playhead
  // ========================================================================

  void TimelineView::paintPlayhead(Graphics &g,
                                   juce::Rectangle<int> area)
  {
    float x = timeToX(playheadSec_);
    if (x < 0 || x > static_cast<float>(getWidth()))
      return;

    g.setColour(config_.playheadColour);
    g.drawVerticalLine(static_cast<int>(x),
                       static_cast<float>(area.getY()),
                       static_cast<float>(area.getBottom()));

    // Playhead triangle at top
    Path tri;
    tri.addTriangle(x - 5.0f, 0, x + 5.0f, 0, x, 8.0f);
    g.fillPath(tri);
  }

  // ========================================================================
  // Mouse interaction
  // ========================================================================

  void TimelineView::mouseWheelMove(const juce::MouseEvent &,
                                    const juce::MouseWheelDetails &wheel)
  {
    // Horizontal scroll with wheel, vertical = zoom
    if (wheel.isReversed || std::abs(wheel.deltaY) < std::abs(wheel.deltaX))
    {
      double delta = -static_cast<double>(wheel.deltaX) *
                     100.0 / config_.pixelsPerSecond;
      scrollTo(config_.viewStartSec + delta);
    }
    else
    {
      double factor = wheel.deltaY > 0 ? 1.15 : (1.0 / 1.15);
      config_.pixelsPerSecond =
          std::clamp(config_.pixelsPerSecond * factor, 10.0, 3000.0);
      repaint();
    }
  }

  void TimelineView::mouseDown(const juce::MouseEvent &e)
  {
    // Click on playhead row sets position
    playheadSec_ = xToTime(static_cast<float>(e.x));
    playheadSec_ = std::clamp(playheadSec_, 0.0, totalDurationSec_);
    repaint();
  }

  void TimelineView::mouseDrag(const juce::MouseEvent &e)
  {
    playheadSec_ = xToTime(static_cast<float>(e.x));
    playheadSec_ = std::clamp(playheadSec_, 0.0, totalDurationSec_);
    repaint();
  }

  // ========================================================================
  // ScrollBar listener
  // ========================================================================

  void TimelineView::scrollBarMoved(ScrollBar *,
                                    double newRangeStart)
  {
    config_.viewStartSec = newRangeStart;
    repaint();
  }

} // namespace samvad::ui
