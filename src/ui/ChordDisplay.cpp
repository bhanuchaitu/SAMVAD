// ============================================================================
// SAMVAD — ChordDisplay.cpp
// ============================================================================
#include "samvad/ui/ChordDisplay.h"

using namespace juce;

namespace
{
  // Returns green/amber/red based on confidence value
  juce::Colour confColour(float c, bool stable)
  {
    if (!stable)
      return juce::Colour(0xFFFF9800u); // amber
    if (c >= 0.75f)
      return juce::Colour(0xFF4CAF50u); // green
    if (c >= 0.45f)
      return juce::Colour(0xFFFF9800u); // amber
    return juce::Colour(0xFFF44336u);   // red
  }
}

namespace samvad::ui
{

  ChordDisplay::ChordDisplay()
  {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
  }

  void ChordDisplay::setChord(const Chord &chord, float confidence, bool isStable)
  {
    chord_ = chord;
    confidence_ = confidence;
    stable_ = isStable;
    valid_ = chord.isValid();
    displayAlpha_ = std::min(displayAlpha_ + kFadeInStep, 1.0f);
    repaint();
  }

  void ChordDisplay::clearChord()
  {
    valid_ = false;
    displayAlpha_ = 0.0f;
    repaint();
  }

  // Called each animation tick (60fps) by JamStationComponent to update fade
  void ChordDisplay::animateAlpha()
  {
    if (valid_ && displayAlpha_ < 1.0f)
    {
      displayAlpha_ = std::min(displayAlpha_ + kFadeInStep, 1.0f);
      repaint();
    }
  }

  void ChordDisplay::paint(Graphics &g)
  {
    const auto bounds = getLocalBounds().toFloat();
    const float alpha = valid_ ? displayAlpha_ : 0.3f;

    if (!valid_)
    {
      // Placeholder — dim "- - -"
      g.setColour(Colour(kColourChordName).withAlpha(0.25f));
      g.setFont(fontRoot_.withHeight(72.0f));
      g.drawText("- - -", bounds, Justification::centred, false);
      return;
    }

    // ---- Stability glow ring ------------------------------------------------
    if (stable_)
    {
      const float cx = bounds.getCentreX();
      const float cy = bounds.getCentreY() + 10.0f;
      const float r = jmin(bounds.getWidth(), bounds.getHeight()) * 0.42f;
      ColourGradient glow(
          Colour(kColourStableGlow).withAlpha(0.10f * alpha), cx, cy,
          Colour(kColourStableGlow).withAlpha(0.0f), cx, cy + r,
          true);
      g.setGradientFill(glow);
      g.fillEllipse(cx - r, cy - r * 0.6f, r * 2.0f, r * 1.2f);
    }

    // ---- Root note (very large) ----------------------------------------------
    const juce::String rootStr = pitchClassName(chord_.root);
    const juce::String qualStr = chordQualityName(chord_.quality);
    const juce::String roleStr = chord_.functionalRole.empty()
                                     ? ""
                                     : juce::String(chord_.functionalRole);

    // Layout: root centred, quality as superscript to the right
    const float rootFontH = jmin(bounds.getHeight() * 0.52f, 140.0f);
    const float qualFontH = rootFontH * 0.40f;
    const float roleFontH = rootFontH * 0.20f;

    Font rootFont = fontRoot_.withHeight(rootFontH).boldened();
    Font qualFont = fontQuality_.withHeight(qualFontH);
    Font roleFont = fontRole_.withHeight(roleFontH);

    float rootW = rootFont.getStringWidthFloat(rootStr);
    float qualW = qualFont.getStringWidthFloat(qualStr);
    float totalW = rootW + qualW + 4.0f;
    float startX = (bounds.getWidth() - totalW) * 0.5f;
    float baseY = bounds.getCentreY() + rootFontH * 0.3f;

    // Root
    g.setFont(rootFont);
    g.setColour(Colour(kColourChordName).withAlpha(alpha));
    g.drawText(rootStr,
               Rectangle<float>(startX, baseY - rootFontH, rootW + 6.0f, rootFontH),
               Justification::bottomLeft, false);

    // Quality (aligned to top of root text, slightly raised)
    g.setFont(qualFont);
    g.setColour(Colour(kColourQuality).withAlpha(alpha));
    g.drawText(qualStr,
               Rectangle<float>(startX + rootW + 4.0f,
                                baseY - rootFontH,
                                qualW + 8.0f, qualFontH + 4.0f),
               Justification::bottomLeft, false);

    // Inversion (below quality, smaller)
    if (chord_.inversion > 0)
    {
      const juce::String invStr = "/" + juce::String(pitchClassName(chord_.bassNote));
      g.setFont(qualFont.withHeight(qualFontH * 0.85f));
      g.setColour(Colour(kColourInversion).withAlpha(alpha));
      g.drawText(invStr,
                 Rectangle<float>(startX + rootW + 4.0f,
                                  baseY - rootFontH + qualFontH + 4.0f,
                                  qualW + 24.0f, qualFontH),
                 Justification::bottomLeft, false);
    }

    // Functional role tag (centred below)
    if (!roleStr.isEmpty())
    {
      const float roleY = baseY + 8.0f;
      const float roleW = roleFont.getStringWidthFloat(roleStr) + 20.0f;
      Rectangle<float> roleBounds((bounds.getWidth() - roleW) * 0.5f,
                                  roleY, roleW, roleFontH + 8.0f);
      g.setColour(Colour(kColourRole).withAlpha(alpha * 0.75f));
      g.fillRoundedRectangle(roleBounds, 4.0f);
      g.setFont(roleFont.boldened());
      g.setColour(juce::Colours::black.withAlpha(alpha));
      g.drawText(roleStr, roleBounds, Justification::centred, false);
    }

    // Confidence dot (small circle, bottom-right corner)
    {
      const float dotR = 6.0f;
      Colour dotColour = confColour(confidence_, stable_);
      g.setColour(dotColour.withAlpha(alpha));
      g.fillEllipse(bounds.getRight() - dotR * 2.5f - 8.0f,
                    bounds.getBottom() - dotR * 2.5f - 8.0f,
                    dotR * 2.5f, dotR * 2.5f);
    }
  }

  void ChordDisplay::resized()
  {
    fontRoot_ = Font(Font::getDefaultSansSerifFontName(), 100.0f, Font::bold);
    fontQuality_ = Font(Font::getDefaultSansSerifFontName(), 40.0f, Font::plain);
    fontRole_ = Font(Font::getDefaultSansSerifFontName(), 18.0f, Font::plain);
  }

} // namespace samvad::ui
