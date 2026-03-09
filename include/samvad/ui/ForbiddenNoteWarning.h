// ============================================================================
// SAMVAD — ForbiddenNoteWarning Component (Phase 3.5 Jam Station UI)
// Flash overlay when a varjya (forbidden) swara is played
// ============================================================================
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <string>
#include <vector>

namespace samvad::ui
{

  /// Displays a pulsing red banner when the player strikes a note that is
  /// forbidden (varjya) in the currently detected raga.
  /// The banner auto-hides after a configurable hold period.
  /// Designed to sit as a transparent overlay atop the raga area.
  class ForbiddenNoteWarning final : public juce::Component,
                                     private juce::Timer
  {
  public:
    ForbiddenNoteWarning();
    ~ForbiddenNoteWarning() override;

    // ---- Data update --------------------------------------------------------

    /// Trigger a warning for a list of forbidden swara names.
    /// Resets the hold timer if already visible.
    void triggerWarning(const std::vector<std::string> &swaraNames,
                        const std::string &ragaName);

    /// Dismiss immediately.
    void dismiss();

    // ---- Configuration ------------------------------------------------------

    /// Duration to display before fading (default 2000ms).
    void setHoldMs(int ms) { holdMs_ = ms; }

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;

  private:
    // juce::Timer — drives fade-out animation at 60fps
    void timerCallback() override;

    std::vector<std::string> swaras_;
    std::string ragaName_;

    float alpha_ = 0.0f;  // 0 = invisible, 1 = fully opaque
    bool fading_ = false; // true when alpha is decreasing
    int holdMs_ = 2000;
    int64_t shownAt_ = 0; // juce::Time::currentTimeMillis() when triggered

    static constexpr float kFadeStep = 0.04f; // per 60fps tick ≈ 2.4% per frame
    static constexpr float kFadeInStep = 0.12f;
  };

} // namespace samvad::ui
