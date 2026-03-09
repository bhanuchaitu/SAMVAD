// ============================================================================
// SAMVAD — ConfidenceMeter Component (Phase 3.5 Jam Station UI)
// Dual animated horizontal bar: Western chord confidence + Indian raga confidence
// ============================================================================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace samvad::ui
{

  /// Draws two labelled horizontal progress bars:
  ///   Left  — Western (chord) confidence
  ///   Right — Indian  (raga)  confidence
  /// Bars are colour-coded green / amber / red based on thresholds.
  /// Values are smoothed with a simple exponential moving average (α = 0.15)
  /// so rapid fluctuations don't produce jarring jumps.
  class ConfidenceMeter final : public juce::Component
  {
  public:
    ConfidenceMeter();
    ~ConfidenceMeter() override = default;

    // ---- Data update --------------------------------------------------------

    /// Update both confidence values [0, 1].  Applies EMA smoothing.
    void setConfidence(float western, float indian, bool isStable);

    /// Set custom labels (default: "Chord" / "Raga").
    void setLabels(const juce::String &leftLabel, const juce::String &rightLabel);

    /// Advance the smoothing animation by one frame (call at 60fps).
    void tick();

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;

    // ---- Colour helpers (shared with other components) ----------------------
    static juce::Colour colourForConfidence(float c, bool stable = true);

  private:
    void drawBar(juce::Graphics &g, juce::Rectangle<int> area,
                 float value, bool stable, const juce::String &label) const;

    float targetWestern_ = 0.0f;
    float targetIndian_ = 0.0f;
    float smoothedWestern_ = 0.0f;
    float smoothedIndian_ = 0.0f;
    bool stable_ = false;

    juce::String leftLabel_ = "Chord";
    juce::String rightLabel_ = "Raga";

    juce::Font labelFont_;

    // EMA smoothing factor (higher = faster response, more jitter)
    static constexpr float kAlpha = 0.15f;

    static constexpr float kHighThreshold = 0.75f;
    static constexpr float kMediumThreshold = 0.45f;
  };

} // namespace samvad::ui
