// ============================================================================
// SAMVAD — RagaDisplay.cpp
// ============================================================================
#include "samvad/ui/RagaDisplay.h"

using namespace juce;

namespace samvad::ui
{

  RagaDisplay::RagaDisplay()
  {
    setOpaque(false);
    setInterceptsMouseClicks(false, false);
  }

  void RagaDisplay::setRaga(const RagaDetectionResult &result, bool isStable)
  {
    result_ = result;
    valid_ = !result.candidates.empty();
    stable_ = isStable;
    repaint();
  }

  void RagaDisplay::clearRaga()
  {
    valid_ = false;
    result_ = {};
    repaint();
  }

  void RagaDisplay::setActiveForbiddenSwaras(const std::vector<std::string> &swaras)
  {
    activeForbidden_ = swaras;
    repaint();
  }

  void RagaDisplay::paint(Graphics &g)
  {
    const auto bounds = getLocalBounds().toFloat();

    if (!valid_)
    {
      g.setFont(fontName_.withHeight(36.0f));
      g.setColour(Colour(kColourNoDetection));
      g.drawText("Listening...", bounds.reduced(16.0f),
                 Justification::centred, false);
      return;
    }

    const auto &top = result_.candidates[0];

    // ---- Tradition badge (top-right) ----------------------------------------
    {
      const bool hindustani = (top.tradition == "hindustani");
      const juce::String badge = hindustani ? "Hindustani" : "Carnatic";
      Colour badgeColour = hindustani ? Colour(kColourTradHindustani)
                                      : Colour(kColourTradCarnatic);
      const float bw = fontBadge_.getStringWidthFloat(badge) + 20.0f;
      const float bh = 24.0f;
      Rectangle<float> badgeRect(bounds.getRight() - bw - 12.0f, 12.0f, bw, bh);
      g.setColour(badgeColour.withAlpha(0.18f));
      g.fillRoundedRectangle(badgeRect, 12.0f);
      g.setColour(badgeColour);
      g.setFont(fontBadge_);
      g.drawText(badge, badgeRect, Justification::centred, false);
    }

    // ---- Primary raga name --------------------------------------------------
    {
      const juce::String name = top.ragaName.empty()
                                    ? juce::String(top.ragaId)
                                    : juce::String(top.ragaName);
      const float nameH = jmin(bounds.getHeight() * 0.38f, 72.0f);
      g.setFont(fontName_.withHeight(nameH).boldened());
      g.setColour(stable_ ? Colour(kColourRagaName)
                          : Colour(kColourRagaName).withAlpha(0.7f));
      g.drawText(name,
                 bounds.withTrimmedTop(16.0f).withHeight(nameH + 8.0f),
                 Justification::centred, false);
    }

    // ---- Confidence bar for top candidate -----------------------------------
    {
      const float barW = bounds.getWidth() * 0.55f;
      const float barH = 5.0f;
      const float barX = (bounds.getWidth() - barW) * 0.5f;
      const float barY = bounds.getHeight() * 0.55f;
      g.setColour(Colours::white.withAlpha(0.10f));
      g.fillRoundedRectangle(barX, barY, barW, barH, 2.5f);
      const Colour barCol = top.confidence >= 0.75f   ? Colour(0xFF4CAF50u)
                            : top.confidence >= 0.45f ? Colour(0xFFFF9800u)
                                                      : Colour(0xFFF44336u);
      g.setColour(barCol.withAlpha(0.85f));
      g.fillRoundedRectangle(barX, barY, barW * top.confidence, barH, 2.5f);
    }

    // ---- Top-3 candidates (small text row) ----------------------------------
    {
      const float rowY = bounds.getHeight() * 0.63f;
      const float rowH = 22.0f;
      g.setFont(fontCandidates_);

      float x = bounds.getWidth() * 0.10f;
      const float slotW = bounds.getWidth() * 0.27f;
      for (size_t i = 0; i < std::min(result_.candidates.size(), size_t(3)); ++i)
      {
        const auto &c = result_.candidates[i];
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%s (%.0f%%)",
                      c.ragaName.empty() ? c.ragaId.c_str() : c.ragaName.c_str(),
                      c.confidence * 100.0f);
        g.setColour(Colour(kColourCandidate).withAlpha(i == 0 ? 1.0f : 0.55f));
        g.drawText(juce::String(buf),
                   Rectangle<float>(x, rowY, slotW, rowH),
                   Justification::centred, true);
        x += slotW + 8.0f;
      }
    }

    // ---- Forbidden swara warning strip --------------------------------------
    if (!activeForbidden_.empty())
    {
      juce::String warningText = "Varjya: ";
      for (size_t i = 0; i < activeForbidden_.size(); ++i)
      {
        if (i > 0)
          warningText += ", ";
        warningText += juce::String(activeForbidden_[i]);
      }
      const float warnY = bounds.getHeight() - 32.0f;
      g.setColour(Colour(kColourForbidden).withAlpha(0.85f));
      g.setFont(fontBadge_.withHeight(15.0f).boldened());
      g.drawText(warningText,
                 Rectangle<float>(0.0f, warnY, bounds.getWidth(), 28.0f),
                 Justification::centred, false);
    }
  }

  void RagaDisplay::resized()
  {
    fontName_ = Font(Font::getDefaultSansSerifFontName(), 56.0f, Font::bold);
    fontCandidates_ = Font(Font::getDefaultSansSerifFontName(), 14.0f, Font::plain);
    fontBadge_ = Font(Font::getDefaultSansSerifFontName(), 12.0f, Font::plain);
  }

} // namespace samvad::ui
