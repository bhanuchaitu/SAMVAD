// ============================================================================
// SAMVAD — ForbiddenNoteWarning.cpp
// ============================================================================
#include "samvad/ui/ForbiddenNoteWarning.h"

#include <numeric>

using namespace juce;

namespace samvad::ui
{

  ForbiddenNoteWarning::ForbiddenNoteWarning()
  {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
    setVisible(false);
  }

  ForbiddenNoteWarning::~ForbiddenNoteWarning()
  {
    stopTimer();
  }

  void ForbiddenNoteWarning::triggerWarning(const std::vector<std::string> &swaraNames,
                                            const std::string &ragaName)
  {
    swaras_ = swaraNames;
    ragaName_ = ragaName;
    alpha_ = 0.0f; // start fade-in
    fading_ = false;
    shownAt_ = Time::currentTimeMillis();
    setVisible(true);
    startTimerHz(60);
  }

  void ForbiddenNoteWarning::dismiss()
  {
    fading_ = true; // start fade-out; timer will hide once at 0
  }

  void ForbiddenNoteWarning::timerCallback()
  {
    if (!fading_)
    {
      // Fade in
      alpha_ = std::min(alpha_ + kFadeInStep, 1.0f);

      // Start fade-out after hold duration
      if (Time::currentTimeMillis() - shownAt_ >= holdMs_)
        fading_ = true;
    }
    else
    {
      // Fade out
      alpha_ = std::max(alpha_ - kFadeStep, 0.0f);
      if (alpha_ <= 0.0f)
      {
        stopTimer();
        setVisible(false);
      }
    }
    repaint();
  }

  void ForbiddenNoteWarning::paint(Graphics &g)
  {
    if (swaras_.empty() || alpha_ <= 0.0f)
      return;

    const auto bounds = getLocalBounds().toFloat();

    // Background: translucent red panel
    g.setColour(Colour(0xFFFF1744u).withAlpha(alpha_ * 0.25f));
    g.fillRoundedRectangle(bounds.reduced(4.0f), 8.0f);

    // Red border
    g.setColour(Colour(0xFFFF1744u).withAlpha(alpha_ * 0.70f));
    g.drawRoundedRectangle(bounds.reduced(4.0f), 8.0f, 1.5f);

    // Build text
    juce::String noteList;
    for (size_t i = 0; i < swaras_.size(); ++i)
    {
      if (i > 0)
        noteList += "  ·  ";
      noteList += juce::String(swaras_[i]);
    }

    const float h = bounds.getHeight();
    const Font iconFont(Font::getDefaultSansSerifFontName(), h * 0.38f, Font::bold);
    const Font textFont(Font::getDefaultSansSerifFontName(), h * 0.28f, Font::bold);
    const Font subFont(Font::getDefaultSansSerifFontName(), h * 0.20f, Font::plain);

    // Warning icon
    g.setFont(iconFont);
    g.setColour(Colour(0xFFFF1744u).withAlpha(alpha_));
    g.drawText(String::fromUTF8("\xe2\x9a\xa0"), // ⚠ UTF-8
               bounds.withWidth(h).withTrimmedLeft(8.0f),
               Justification::centred, false);

    // Main label
    g.setFont(textFont);
    g.setColour(Colour(0xFFFFCDD2u).withAlpha(alpha_)); // red-100
    g.drawText(juce::String("Forbidden ") + (swaras_.size() == 1 ? "Swara" : "Swaras"),
               bounds.withTrimmedLeft(h + 4.0f).withHeight(h * 0.50f),
               Justification::centredLeft, false);

    // Note names
    g.setFont(subFont);
    g.setColour(Colour(0xFFFFFFFFu).withAlpha(alpha_ * 0.85f));
    g.drawText(noteList,
               bounds.withTrimmedLeft(h + 4.0f).withTrimmedTop(h * 0.48f),
               Justification::centredLeft, true);
  }

} // namespace samvad::ui
