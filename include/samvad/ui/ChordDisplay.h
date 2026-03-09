// ============================================================================
// SAMVAD — ChordDisplay Component (Phase 3.5 Jam Station UI)
// Large, high-contrast chord name panel for live performance HUD
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>

namespace samvad::ui
{

  /// Renders the currently detected chord as a large centred label.
  /// Shows: root + quality (e.g. "Cmaj7"), inversion tag, functional role,
  ///        and a stability glow ring. Fades in on chord change.
  class ChordDisplay final : public juce::Component
  {
  public:
    ChordDisplay();
    ~ChordDisplay() override = default;

    // ---- Data update --------------------------------------------------------

    /// Update the displayed chord.  Call from the JUCE message thread.
    void setChord(const Chord &chord, float confidence, bool isStable);

    /// Clear the display (no chord).
    void clearChord();

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;

    // ---- Colour scheme tokens (public so JamStationComponent can share) -----
    static constexpr uint32_t kColourBackground = 0x00000000; // transparent
    static constexpr uint32_t kColourChordName = 0xFFFFFFFF;  // white
    static constexpr uint32_t kColourQuality = 0xFFB3B3B3;    // light grey
    static constexpr uint32_t kColourInversion = 0xFF808080;  // mid grey
    static constexpr uint32_t kColourRole = 0xFF64B5F6;       // blue-200
    static constexpr uint32_t kColourStableGlow = 0xFF69F0AE; // spring-green
    static constexpr uint32_t kColourUnstable = 0xFFFF9800;   // amber

  private:
    void animateAlpha();

    Chord chord_;
    float confidence_ = 0.0f;
    bool valid_ = false;
    bool stable_ = false;
    float displayAlpha_ = 0.0f; // 0→1 fade-in (driven by JamStationComponent timer)

    // Fonts built in resized()
    juce::Font fontRoot_, fontQuality_, fontRole_;

    static constexpr float kFadeInStep = 0.08f;
  };

} // namespace samvad::ui
