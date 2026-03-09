// ============================================================================
// SAMVAD — RagaDisplay Component (Phase 3.5 Jam Station UI)
// Shows top raga candidate, tradition badge, and forbidden-note indicator
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <string>

namespace samvad::ui
{

  /// Renders the current raga detection result.
  /// Primary row: raga name (bold) + tradition badge (Hindustani / Carnatic).
  /// Secondary row: top-3 candidates with confidence percentages.
  /// Warning strip: appears when forbidden (varjya) swaras are active.
  class RagaDisplay final : public juce::Component
  {
  public:
    RagaDisplay();
    ~RagaDisplay() override = default;

    // ---- Data update --------------------------------------------------------

    /// Set the latest raga detection result.
    void setRaga(const RagaDetectionResult &result, bool isStable);

    /// Clear the display.
    void clearRaga();

    /// Set active forbidden swaras for real-time warning (note names).
    void setActiveForbiddenSwaras(const std::vector<std::string> &swaras);

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;

    // ---- Colour tokens ------------------------------------------------------
    static constexpr uint32_t kColourRagaName = 0xFFF5C842;       // golden
    static constexpr uint32_t kColourTradHindustani = 0xFF90CAF9; // blue-200
    static constexpr uint32_t kColourTradCarnatic = 0xFFA5D6A7;   // green-200
    static constexpr uint32_t kColourCandidate = 0xFFB0BEC5;      // blue-grey
    static constexpr uint32_t kColourForbidden = 0xFFFF1744;      // red-A400
    static constexpr uint32_t kColourNoDetection = 0xFF546E7A;    // blue-grey-600

  private:
    RagaDetectionResult result_;
    bool valid_ = false;
    bool stable_ = false;
    std::vector<std::string> activeForbidden_;

    juce::Font fontName_, fontCandidates_, fontBadge_;
  };

} // namespace samvad::ui
