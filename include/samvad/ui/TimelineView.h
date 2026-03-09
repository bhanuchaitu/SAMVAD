// ============================================================================
// SAMVAD — TimelineView (Phase 4: DAW-Style Timeline UI)
// JUCE component that displays a horizontal timeline with multiple lanes:
//   - Structural lane (Intro, Verse, Chorus, etc.)
//   - Chord / Raga lane (chord progression + raga shifts overlay)
//   - Piano Roll lane (note blocks + pitch contour overlay)
// ============================================================================
#pragma once

#include "samvad/transcription/ExactNotePipeline.h"
#include "samvad/analysis/StructuralAnalyzer.h"
#include "samvad/analysis/MidiFileAnalyzer.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace samvad::ui
{

  // ========================================================================
  // Lane configuration
  // ========================================================================

  struct TimelineConfig
  {
    float structuralLaneHeight = 32.0f; ///< pixels
    float chordLaneHeight = 48.0f;
    float pianoRollHeight = 300.0f;

    // Zoom / scroll
    double pixelsPerSecond = 80.0; ///< horizontal zoom
    double viewStartSec = 0.0;     ///< scroll position

    // Colors (ARGB)
    juce::Colour backgroundColour{0xFF1E1E2E};
    juce::Colour structuralColour{0xFF89B4FA};
    juce::Colour chordColour{0xFFA6E3A1};
    juce::Colour ragaColour{0xFFFAB387};
    juce::Colour noteColour{0xFF89DCEB};
    juce::Colour pitchContourColour{0xFFCBA6F7};
    juce::Colour playheadColour{0xFFFFFFFF};
    juce::Colour gridColour{0x30FFFFFF};

    // Note display
    int lowestMidi = 36;  ///< lowest visible MIDI note
    int highestMidi = 96; ///< highest visible MIDI note
    bool showPitchContour = true;
    bool showGamakaMarkers = true;
    bool showBeatGrid = true;
  };

  // ========================================================================
  // TimelineView
  // ========================================================================

  class TimelineView : public juce::Component,
                       public juce::ScrollBar::Listener
  {
  public:
    TimelineView();
    ~TimelineView() override;

    /// Load analysis data for display.
    void setAnalysisData(const transcription::FullAnalysisData &data);

    /// Load pipeline result directly.
    void setPipelineResult(const transcription::PipelineResult &result);

    /// Set/get configuration.
    void setConfig(const TimelineConfig &config);
    const TimelineConfig &getConfig() const { return config_; }

    /// Set the current playback position (seconds).
    void setPlayheadPosition(double seconds);

    /// Zoom to fit entire duration.
    void zoomToFit();

    /// Zoom in/out.
    void zoomIn();
    void zoomOut();

    /// Scroll to a specific time position.
    void scrollTo(double seconds);

    /// Get the total duration.
    [[nodiscard]] double getTotalDuration() const { return totalDurationSec_; }

    // ---- juce::Component overrides --------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;
    void mouseWheelMove(const juce::MouseEvent &e,
                        const juce::MouseWheelDetails &wheel) override;
    void mouseDown(const juce::MouseEvent &e) override;
    void mouseDrag(const juce::MouseEvent &e) override;

    // ---- ScrollBar::Listener --------------------------------------------
    void scrollBarMoved(juce::ScrollBar *bar,
                        double newRangeStart) override;

  private:
    TimelineConfig config_;
    double totalDurationSec_ = 0.0;
    double playheadSec_ = 0.0;

    // Data
    std::vector<analysis::StructuralSegment> structure_;
    std::vector<transcription::HarmonicSlice> chordSlices_;
    std::vector<transcription::RagaShift> ragaShifts_;
    std::vector<transcription::TranscribedNote> notes_;
    std::vector<transcription::PitchContourPoint> contour_;
    std::vector<transcription::MicrotonalNote> microtonalNotes_;
    std::vector<analysis::BeatMarker> beats_;

    // UI components
    std::unique_ptr<juce::ScrollBar> hScrollBar_;

    // ---- Painting helpers -----------------------------------------------
    void paintStructuralLane(juce::Graphics &g, juce::Rectangle<int> area);
    void paintChordLane(juce::Graphics &g, juce::Rectangle<int> area);
    void paintPianoRoll(juce::Graphics &g, juce::Rectangle<int> area);
    void paintBeatGrid(juce::Graphics &g, juce::Rectangle<int> area);
    void paintPlayhead(juce::Graphics &g, juce::Rectangle<int> area);
    void paintPitchContour(juce::Graphics &g, juce::Rectangle<int> area);
    void paintGamakaMarkers(juce::Graphics &g, juce::Rectangle<int> area);

    // ---- Coordinate helpers --------------------------------------------
    float timeToX(double timeSec) const;
    double xToTime(float x) const;
    float midiToY(int midiNote, juce::Rectangle<int> area) const;
  };

} // namespace samvad::ui
