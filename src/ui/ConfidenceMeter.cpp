// ============================================================================
// SAMVAD — ConfidenceMeter.cpp
// ============================================================================
#include "samvad/ui/ConfidenceMeter.h"

#include <algorithm>
#include <cmath>

using namespace juce;

namespace samvad::ui
{

  ConfidenceMeter::ConfidenceMeter()
  {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
  }

  // static
  Colour ConfidenceMeter::colourForConfidence(float c, bool stable)
  {
    if (!stable)
      return Colour(0xFFFF9800u); // amber — unstable
    if (c >= kHighThreshold)
      return Colour(0xFF4CAF50u); // green
    if (c >= kMediumThreshold)
      return Colour(0xFFFF9800u); // amber
    return Colour(0xFFF44336u);   // red
  }

  void ConfidenceMeter::setConfidence(float western, float indian, bool isStable)
  {
    targetWestern_ = std::clamp(western, 0.0f, 1.0f);
    targetIndian_ = std::clamp(indian, 0.0f, 1.0f);
    stable_ = isStable;
  }

  void ConfidenceMeter::setLabels(const String &leftLabel, const String &rightLabel)
  {
    leftLabel_ = leftLabel;
    rightLabel_ = rightLabel;
    repaint();
  }

  void ConfidenceMeter::tick()
  {
    // Exponential moving average
    const float prevW = smoothedWestern_;
    const float prevI = smoothedIndian_;
    smoothedWestern_ += kAlpha * (targetWestern_ - smoothedWestern_);
    smoothedIndian_ += kAlpha * (targetIndian_ - smoothedIndian_);
    if (std::abs(smoothedWestern_ - prevW) > 0.001f ||
        std::abs(smoothedIndian_ - prevI) > 0.001f)
      repaint();
  }

  void ConfidenceMeter::paint(Graphics &g)
  {
    const auto bounds = getLocalBounds();
    const int half = bounds.getWidth() / 2;
    const int gap = 8;
    const int padX = 12;
    const int padY = 10;

    const auto leftArea = bounds.withWidth(half - gap / 2).reduced(padX, padY);
    const auto rightArea = bounds.withLeft(half + gap / 2).reduced(padX, padY);

    drawBar(g, leftArea, smoothedWestern_, stable_, leftLabel_);
    drawBar(g, rightArea, smoothedIndian_, stable_, rightLabel_);
  }

  void ConfidenceMeter::drawBar(Graphics &g,
                                Rectangle<int> area,
                                float value,
                                bool stable,
                                const String &label) const
  {
    const float r = 5.0f;

    // Label
    g.setFont(labelFont_);
    g.setColour(Colour(0xFFB0B0B0u));
    const int labelH = 18;
    g.drawText(label,
               area.withHeight(labelH),
               Justification::centredLeft, false);

    // Percentage text (right-aligned)
    char pctBuf[8];
    std::snprintf(pctBuf, sizeof(pctBuf), "%.0f%%", value * 100.0f);
    g.setColour(Colour(0xFFE0E0E0u));
    g.drawText(juce::String(pctBuf),
               area.withHeight(labelH),
               Justification::centredRight, false);

    // Track
    const auto trackRect = area.withTrimmedTop(labelH + 4)
                               .withHeight(area.getHeight() - labelH - 4);
    g.setColour(Colour(0xFF2A2A2Au));
    g.fillRoundedRectangle(trackRect.toFloat(), r);

    // Fill
    const Colour fillCol = colourForConfidence(value, stable);
    const float fillW = static_cast<float>(trackRect.getWidth()) * value;
    if (fillW > r * 2.0f)
    {
      g.setColour(fillCol.withAlpha(0.90f));
      g.fillRoundedRectangle(trackRect.toFloat().withWidth(fillW), r);
    }

    // Subtle inner glow on the fill edge
    if (value > 0.05f)
    {
      g.setColour(Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.12f));
      g.fillRoundedRectangle(
          trackRect.toFloat().withWidth(fillW).withHeight(trackRect.getHeight() * 0.4f),
          r * 0.6f);
    }
  }

  void ConfidenceMeter::resized()
  {
    labelFont_ = Font(Font::getDefaultSansSerifFontName(), 13.0f, Font::plain);
  }

} // namespace samvad::ui
