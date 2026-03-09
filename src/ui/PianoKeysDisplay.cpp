// ============================================================================
// SAMVAD — PianoKeysDisplay.cpp
// ============================================================================
#include "samvad/ui/PianoKeysDisplay.h"

using namespace juce;

namespace samvad::ui
{

  PianoKeysDisplay::PianoKeysDisplay()
  {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
    velocities_.fill(0);
  }

  void PianoKeysDisplay::setActiveNotes(const ActiveNoteState &state)
  {
    for (int i = kLowestNote; i <= kHighestNote; ++i)
      velocities_[static_cast<size_t>(i - kLowestNote)] = state.velocities[static_cast<size_t>(i)];
    repaint();
  }

  void PianoKeysDisplay::setChordTones(const PitchClassSet &pcs)
  {
    chordTones_ = pcs;
    repaint();
  }

  void PianoKeysDisplay::setForbiddenPCs(const PitchClassSet &pcs)
  {
    forbiddenPCs_ = pcs;
    repaint();
  }

  void PianoKeysDisplay::resized()
  {
    buildKeyLayout();
  }

  void PianoKeysDisplay::buildKeyLayout()
  {
    keyLayout_.clear();

    // Count white keys in range
    int whiteCount = 0;
    for (int n = kLowestNote; n <= kHighestNote; ++n)
      if (!isBlackKey(n))
        ++whiteCount;

    const float totalW = static_cast<float>(getWidth());
    const float totalH = static_cast<float>(getHeight());
    whiteKeyW_ = totalW / static_cast<float>(whiteCount);
    whiteKeyH_ = totalH;
    blackKeyW_ = whiteKeyW_ * 0.60f;
    blackKeyH_ = totalH * 0.60f;

    // First pass: white keys
    float wx = 0.0f;
    for (int n = kLowestNote; n <= kHighestNote; ++n)
    {
      if (!isBlackKey(n))
      {
        keyLayout_.push_back({n, false, {wx, 0.0f, whiteKeyW_ - 1.5f, whiteKeyH_}});
        wx += whiteKeyW_;
      }
    }

    // Second pass: black keys (drawn on top)
    float prevWhiteX = -1.0f;
    for (auto &k : keyLayout_)
    {
      // Place black key after each white key that can have one (C,D,F,G,A)
      const int pc = k.midiNote % 12;
      // Black key to the right: C→C#, D→D#, F→F#, G→G#, A→A#
      bool hasRightBlack = (pc == 0 || pc == 2 || pc == 5 || pc == 7 || pc == 9);
      if (hasRightBlack)
      {
        const int blackNote = k.midiNote + 1;
        if (blackNote <= kHighestNote)
        {
          const float bx = k.bounds.getRight() - blackKeyW_ * 0.55f;
          keyLayout_.push_back({blackNote, true, {bx, 0.0f, blackKeyW_, blackKeyH_}});
        }
      }
      (void)prevWhiteX;
    }

    // Sort: white first, then black (so black draws on top)
    std::stable_sort(keyLayout_.begin(), keyLayout_.end(),
                     [](const KeyRect &a, const KeyRect &b)
                     { return static_cast<int>(a.isBlack) < static_cast<int>(b.isBlack); });
  }

  void PianoKeysDisplay::paint(Graphics &g)
  {
    // Background
    g.setColour(Colour(0xFF1A1A1Au));
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 6.0f);

    for (const auto &key : keyLayout_)
    {
      const int idx = key.midiNote - kLowestNote;
      const bool inRange = idx >= 0 && idx < kKeyCount;
      const float velocity = inRange ? static_cast<float>(velocities_[static_cast<size_t>(idx)]) / 127.0f
                                     : 0.0f;
      const bool isActive = inRange && velocities_[static_cast<size_t>(idx)] > 0;
      const PitchClass pc = static_cast<PitchClass>(key.midiNote % 12);
      const bool isChord = chordTones_.has(pc);
      const bool isForbid = forbiddenPCs_.has(pc);

      Colour fill;
      if (key.isBlack)
      {
        if (isActive)
          fill = Colour(0xFF2979FFu).withAlpha(0.60f + 0.40f * velocity);
        else if (isForbid)
          fill = Colour(0xFFB71C1Cu); // dark red
        else if (isChord)
          fill = Colour(0xFF1B5E20u); // dark green
        else
          fill = Colour(0xFF1C1C1Cu);
      }
      else
      {
        if (isActive)
          fill = Colour(0xFF82B1FFu).interpolatedWith(Colour(0xFF2979FFu), velocity);
        else if (isForbid)
          fill = Colour(0xFFFFCDD2u); // red-100
        else if (isChord)
          fill = Colour(0xFFA5D6A7u); // green-200
        else
          fill = Colour(0xFFF5F5F5u);
      }

      g.setColour(fill);
      g.fillRoundedRectangle(key.bounds, key.isBlack ? 2.0f : 3.0f);

      // Key border
      g.setColour(Colour(0xFF0D0D0Du));
      g.drawRoundedRectangle(key.bounds, key.isBlack ? 2.0f : 3.0f, 1.0f);

      // Velocity glow on active white keys
      if (isActive && !key.isBlack && velocity > 0.3f)
      {
        ColourGradient glow(
            Colour(0xFF2979FFu).withAlpha(0.25f * velocity),
            key.bounds.getCentreX(), key.bounds.getY(),
            Colour(0xFF2979FFu).withAlpha(0.0f),
            key.bounds.getCentreX(), key.bounds.getBottom(),
            false);
        g.setGradientFill(glow);
        g.fillRoundedRectangle(key.bounds, 3.0f);
      }
    }
  }

} // namespace samvad::ui
