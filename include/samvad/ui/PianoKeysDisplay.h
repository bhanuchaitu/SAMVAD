// ============================================================================
// SAMVAD — PianoKeysDisplay Component (Phase 3.5 Jam Station UI)
// Mini 2-octave keyboard visualising active MIDI notes + chord tones
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace samvad::ui
{

  /// Renders 25 piano keys (C3 – C5) with real-time highlight:
  ///   - Active held notes   → bright blue fill
  ///   - Chord tones         → subtle green fill (background indicator)
  ///   - Forbidden swaras    → red tint on the key
  ///
  /// Velocity is encoded as fill brightness (soft = 60%, hard = 100%).
  class PianoKeysDisplay final : public juce::Component
  {
  public:
    // Range: C3 (MIDI 48) → C5 (MIDI 72) inclusive = 25 keys
    static constexpr int kLowestNote = 48;  // C3
    static constexpr int kHighestNote = 72; // C5
    static constexpr int kKeyCount = kHighestNote - kLowestNote + 1;

    PianoKeysDisplay();
    ~PianoKeysDisplay() override = default;

    // ---- Data update --------------------------------------------------------

    /// Update from active note state snapshot.
    void setActiveNotes(const ActiveNoteState &state);

    /// Provide the pitch-class set of the current chord (green tint keys).
    void setChordTones(const PitchClassSet &pcs);

    /// Provide forbidden pitch classes (red tint keys).
    void setForbiddenPCs(const PitchClassSet &pcs);

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;

  private:
    void buildKeyLayout();

    struct KeyRect
    {
      int midiNote;
      bool isBlack;
      juce::Rectangle<float> bounds;
    };

    std::array<uint8_t, kKeyCount> velocities_{};
    PitchClassSet chordTones_;
    PitchClassSet forbiddenPCs_;
    std::vector<KeyRect> keyLayout_;

    // Dimensions updated in resized()
    float whiteKeyW_ = 14.0f;
    float whiteKeyH_ = 60.0f;
    float blackKeyW_ = 9.0f;
    float blackKeyH_ = 38.0f;

    static bool isBlackKey(int midiNote)
    {
      const int pc = midiNote % 12;
      return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }
  };

} // namespace samvad::ui
