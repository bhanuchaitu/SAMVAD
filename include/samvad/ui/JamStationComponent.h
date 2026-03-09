// ============================================================================
// SAMVAD — JamStationComponent (Phase 3.5 — Mode 1: Live Performance HUD)
// Full-screen dark JUCE component: chord, raga, confidence, piano, warnings
// ============================================================================
#pragma once

#include "samvad/ui/ChordDisplay.h"
#include "samvad/ui/RagaDisplay.h"
#include "samvad/ui/ConfidenceMeter.h"
#include "samvad/ui/ForbiddenNoteWarning.h"
#include "samvad/ui/PianoKeysDisplay.h"

#include "samvad/core/UIMessageQueue.h"
#include "samvad/core/UIRenderer.h"
#include "samvad/core/Engine.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <memory>
#include <atomic>

namespace samvad::ui
{

  // ============================================================================
  // JamStationComponent
  // ============================================================================

  /// Root JUCE component for Mode 1 — Jam Station.
  ///
  /// Layout (top → bottom, 1200 × 700 default):
  ///   ┌─────────────────────────────────────┐
  ///   │  Top bar: MIDI status + latency     │  44 px
  ///   ├─────────────────────────────────────┤
  ///   │         ChordDisplay                │  ~280 px
  ///   ├─────────────────────────────────────┤
  ///   │         RagaDisplay                 │  ~180 px
  ///   ├─────────────────────────────────────┤
  ///   │      ConfidenceMeter (dual bar)     │  60 px
  ///   ├─────────────────────────────────────┤
  ///   │       PianoKeysDisplay              │  80 px
  ///   ├─────────────────────────────────────┤
  ///   │    Status / analysis message bar    │  56 px
  ///   └─────────────────────────────────────┘
  ///
  /// A ForbiddenNoteWarning overlay floats above the RagaDisplay area.
  ///
  /// Timer-driven at 60fps:
  ///   1. Drain UIMessageQueue → update UIDisplayState
  ///   2. Push state into sub-components
  ///   3. repaint()
  class JamStationComponent final : public juce::Component,
                                    private juce::Timer
  {
  public:
    /// @param queue  Live UIMessageQueue from Engine.  May be nullptr for
    ///               offline/test mode (display will remain empty).
    explicit JamStationComponent(samvad::UIMessageQueue *queue = nullptr);
    ~JamStationComponent() override;

    // ---- Configuration ------------------------------------------------------

    /// Attach an Engine so the component can also issue commands
    /// (open MIDI device, start/stop analysis, etc.).
    void setEngine(samvad::Engine *engine) { engine_ = engine; }

    /// Populate the MIDI device drop-down.
    void refreshMidiDeviceList(const juce::StringArray &devices);

    // ---- juce::Component ----------------------------------------------------
    void paint(juce::Graphics &g) override;
    void resized() override;

    // ---- Metrics (for tests / overlay) --------------------------------------
    [[nodiscard]] double currentFPS() const noexcept { return fps_; }
    [[nodiscard]] double latencyMs() const noexcept { return latencyMs_; }

  private:
    // juce::Timer — 60fps heartbeat
    void timerCallback() override;

    // Message processing
    void drainQueue();
    void applyChordUpdate(const UIChordUpdate &m);
    void applyRagaUpdate(const UIRagaUpdate &m);
    void applyNotesUpdate(const UINotesUpdate &m);
    void applyConfUpdate(const UIConfidenceUpdate &m);
    void applyLatencyUpdate(const UILatencyUpdate &m);
    void applyStatusUpdate(const UIStatusMessage &m);
    void applyMidiStatus(const UIMidiStatus &m);

    // Sub-components (owned)
    ChordDisplay chordDisplay_;
    RagaDisplay ragaDisplay_;
    ConfidenceMeter confidenceMeter_;
    ForbiddenNoteWarning forbiddenWarning_;
    PianoKeysDisplay pianoKeys_;

    // Top-bar widgets
    juce::Label titleLabel_;
    juce::Label midiStatusLabel_;
    juce::Label latencyLabel_;
    juce::ComboBox midiDeviceBox_;

    // Bottom status bar
    juce::Label statusLabel_;

    // Data
    samvad::UIMessageQueue *queue_ = nullptr;
    samvad::Engine *engine_ = nullptr;

    // Cached display state
    samvad::UIDisplayState state_;

    // FPS tracking
    int64_t lastFrameTime_ = 0;
    double fps_ = 0.0;
    double latencyMs_ = 0.0;

    // Frame counter for alpha animations
    uint32_t frameCount_ = 0;

    static constexpr int kTopBarH = 44;
    static constexpr int kChordH = 280;
    static constexpr int kRagaH = 180;
    static constexpr int kMeterH = 60;
    static constexpr int kPianoH = 80;
    static constexpr int kStatusH = 56;

    static constexpr uint32_t kBgColour = 0xFF0D0D0D; // near-black
    static constexpr uint32_t kSurfaceColour = 0xFF1A1A1A;
    static constexpr uint32_t kBorderColour = 0xFF2A2A2A;
    static constexpr uint32_t kTextDim = 0xFF808080;
  };

  // ============================================================================
  // JamStationWindow
  // ============================================================================

  /// DocumentWindow that hosts JamStationComponent.
  class JamStationWindow final : public juce::DocumentWindow
  {
  public:
    JamStationWindow(const juce::String &title,
                     samvad::UIMessageQueue *queue,
                     samvad::Engine *engine);

    void closeButtonPressed() override;

    JamStationComponent &getContentComponent();

  private:
    std::unique_ptr<JamStationComponent> content_;
  };

} // namespace samvad::ui
