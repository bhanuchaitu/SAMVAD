// ============================================================================
// SAMVAD — JamStationComponent.cpp
// ============================================================================
#include "samvad/ui/JamStationComponent.h"

#include <variant>
#include <cmath>

using namespace juce;

namespace samvad::ui
{

  // ============================================================================
  // JamStationComponent
  // ============================================================================

  JamStationComponent::JamStationComponent(samvad::UIMessageQueue *queue)
      : queue_(queue)
  {
    setSize(1200, 700);
    setOpaque(true);

    // ---- Title label --------------------------------------------------------
    titleLabel_.setText("SAMVAD  \xe2\x80\x94  Jam Station", dontSendNotification);
    titleLabel_.setFont(Font(Font::getDefaultSansSerifFontName(), 16.0f, Font::bold));
    titleLabel_.setColour(Label::textColourId, Colour(0xFFE0E0E0u));
    titleLabel_.setJustificationType(Justification::centredLeft);
    addAndMakeVisible(titleLabel_);

    // ---- MIDI device combo --------------------------------------------------
    midiDeviceBox_.setTextWhenNothingSelected("No MIDI device");
    midiDeviceBox_.setColour(ComboBox::backgroundColourId, Colour(0xFF2A2A2Au));
    midiDeviceBox_.setColour(ComboBox::textColourId, Colour(0xFFB0B0B0u));
    midiDeviceBox_.setColour(ComboBox::outlineColourId, Colour(0xFF3A3A3Au));
    midiDeviceBox_.setColour(ComboBox::arrowColourId, Colour(0xFF808080u));
    midiDeviceBox_.onChange = [this]
    {
      if (engine_ && midiDeviceBox_.getSelectedItemIndex() >= 0)
      {
        // Will be wired to engine's openDevice in a later integration pass
      }
    };
    addAndMakeVisible(midiDeviceBox_);

    // ---- MIDI status label --------------------------------------------------
    midiStatusLabel_.setFont(Font(Font::getDefaultSansSerifFontName(), 13.0f, Font::plain));
    midiStatusLabel_.setColour(Label::textColourId, Colour(0xFF546E7Au));
    midiStatusLabel_.setJustificationType(Justification::centredRight);
    addAndMakeVisible(midiStatusLabel_);

    // ---- Latency label ------------------------------------------------------
    latencyLabel_.setFont(Font(Font::getDefaultMonospacedFontName(), 12.0f, Font::plain));
    latencyLabel_.setColour(Label::textColourId, Colour(0xFF607D8Bu));
    latencyLabel_.setJustificationType(Justification::centredRight);
    addAndMakeVisible(latencyLabel_);

    // ---- Status bar ---------------------------------------------------------
    statusLabel_.setFont(Font(Font::getDefaultSansSerifFontName(), 13.0f, Font::plain));
    statusLabel_.setColour(Label::textColourId, Colour(0xFF78909Cu));
    statusLabel_.setJustificationType(Justification::centredLeft);
    statusLabel_.setText("Ready — connect a MIDI device to begin", dontSendNotification);
    addAndMakeVisible(statusLabel_);

    // ---- Sub-components -----------------------------------------------------
    addAndMakeVisible(chordDisplay_);
    addAndMakeVisible(ragaDisplay_);
    addAndMakeVisible(confidenceMeter_);
    addAndMakeVisible(pianoKeys_);

    // Forbidden warning floats above the raga area
    addAndMakeVisible(forbiddenWarning_);

    // ---- Start 60fps timer --------------------------------------------------
    startTimerHz(60);
    lastFrameTime_ = Time::currentTimeMillis();
  }

  JamStationComponent::~JamStationComponent()
  {
    stopTimer();
  }

  // ---- Configuration ----------------------------------------------------------

  void JamStationComponent::refreshMidiDeviceList(const StringArray &devices)
  {
    midiDeviceBox_.clear(dontSendNotification);
    for (int i = 0; i < devices.size(); ++i)
      midiDeviceBox_.addItem(devices[i], i + 1);
  }

  // ---- juce::Timer (60fps) ----------------------------------------------------

  void JamStationComponent::timerCallback()
  {
    // FPS measurement
    const int64_t now = Time::currentTimeMillis();
    const int64_t dt = now - lastFrameTime_;
    lastFrameTime_ = now;
    if (dt > 0)
      fps_ = fps_ * 0.93 + (1000.0 / static_cast<double>(dt)) * 0.07; // EMA

    // Drain message queue
    drainQueue();

    // Advance confidence meter smoothing
    confidenceMeter_.tick();

    ++frameCount_;
  }

  // ---- Message processing -----------------------------------------------------

  void JamStationComponent::drainQueue()
  {
    if (!queue_)
      return;

    auto messages = queue_->drain(64); // max 64 per frame
    for (const auto &msg : messages)
    {
      std::visit([this](const auto &m)
                 {
            using T = std::decay_t<decltype(m)>;
            if      constexpr (std::is_same_v<T, UIChordUpdate>)     applyChordUpdate(m);
            else if constexpr (std::is_same_v<T, UIRagaUpdate>)      applyRagaUpdate(m);
            else if constexpr (std::is_same_v<T, UINotesUpdate>)     applyNotesUpdate(m);
            else if constexpr (std::is_same_v<T, UIConfidenceUpdate>) applyConfUpdate(m);
            else if constexpr (std::is_same_v<T, UILatencyUpdate>)   applyLatencyUpdate(m);
            else if constexpr (std::is_same_v<T, UIStatusMessage>)   applyStatusUpdate(m);
            else if constexpr (std::is_same_v<T, UIMidiStatus>)      applyMidiStatus(m); }, msg);
    }
  }

  void JamStationComponent::applyChordUpdate(const UIChordUpdate &m)
  {
    state_.currentChord = m.chord;
    state_.chordValid = m.chord.isValid();
    state_.westernConfidence = m.confidence;
    state_.latencyMs = m.latencyMs;
    latencyMs_ = m.latencyMs;
    chordDisplay_.setChord(m.chord, m.confidence, state_.isStable);

    // Update piano chord tones
    PitchClassSet pcs;
    pcs.set(m.chord.root);
    pianoKeys_.setChordTones(pcs);

    // Update latency label
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f ms", m.latencyMs);
    latencyLabel_.setText(juce::String(buf), dontSendNotification);
  }

  void JamStationComponent::applyRagaUpdate(const UIRagaUpdate &m)
  {
    state_.currentRaga = m.result;
    state_.ragaValid = !m.result.candidates.empty();
    ragaDisplay_.setRaga(m.result, state_.isStable);

    // Check forbidden notes
    if (!m.result.candidates.empty() && m.result.candidates[0].hasForbiddenNotes)
    {
      std::vector<std::string> forb;
      for (uint8_t n : m.result.forbiddenNotes)
      {
        const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        forb.push_back(names[n % 12]);
      }
      ragaDisplay_.setActiveForbiddenSwaras(forb);
      forbiddenWarning_.triggerWarning(forb, m.result.candidates[0].ragaId);
      pianoKeys_.setForbiddenPCs(state_.activeNotes.toPitchClassSet()); // simplified
    }
    else
    {
      ragaDisplay_.setActiveForbiddenSwaras({});
      forbiddenWarning_.dismiss();
    }
  }

  void JamStationComponent::applyNotesUpdate(const UINotesUpdate &m)
  {
    state_.activeNotes = m.noteState;
    pianoKeys_.setActiveNotes(m.noteState);
  }

  void JamStationComponent::applyConfUpdate(const UIConfidenceUpdate &m)
  {
    state_.westernConfidence = m.westernConfidence;
    state_.indianConfidence = m.indianConfidence;
    state_.isStable = m.isStable;
    confidenceMeter_.setConfidence(m.westernConfidence, m.indianConfidence, m.isStable);
    chordDisplay_.setChord(state_.currentChord, m.westernConfidence, m.isStable);
  }

  void JamStationComponent::applyLatencyUpdate(const UILatencyUpdate &m)
  {
    latencyMs_ = m.avgMs;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "avg %.1f ms  |  %llu fps",
                  m.avgMs, static_cast<unsigned long long>(std::llround(fps_)));
    latencyLabel_.setText(juce::String(buf), dontSendNotification);
  }

  void JamStationComponent::applyStatusUpdate(const UIStatusMessage &m)
  {
    state_.statusMessage = m.message;
    Colour col;
    switch (m.level)
    {
    case UIStatusMessage::Level::Warning:
      col = Colour(0xFFFF9800u);
      break;
    case UIStatusMessage::Level::Error:
      col = Colour(0xFFF44336u);
      break;
    default:
      col = Colour(0xFF78909Cu);
      break;
    }
    statusLabel_.setColour(Label::textColourId, col);
    statusLabel_.setText(m.message, dontSendNotification);
  }

  void JamStationComponent::applyMidiStatus(const UIMidiStatus &m)
  {
    state_.midiConnected = m.connected;
    state_.midiDeviceName = m.deviceName;
    if (m.connected)
    {
      midiStatusLabel_.setColour(Label::textColourId, Colour(0xFF69F0AEu));
      midiStatusLabel_.setText(String::fromUTF8("\xe2\x97\x8f") + "  " + m.deviceName,
                               dontSendNotification);
    }
    else
    {
      midiStatusLabel_.setColour(Label::textColourId, Colour(0xFFF44336u));
      midiStatusLabel_.setText(String::fromUTF8("\xe2\x97\x8f") + "  Disconnected",
                               dontSendNotification);
    }
  }

  // ---- Layout -----------------------------------------------------------------

  void JamStationComponent::paint(Graphics &g)
  {
    const auto bounds = getLocalBounds();

    // Full background
    g.fillAll(Colour(kBgColour));

    // Top bar separator
    g.setColour(Colour(kBorderColour));
    g.drawHorizontalLine(kTopBarH - 1, 0.0f, static_cast<float>(bounds.getWidth()));

    // Chord/raga divider
    const int chordBottom = kTopBarH + kChordH;
    g.drawHorizontalLine(chordBottom - 1, 16.0f, static_cast<float>(bounds.getWidth() - 16));

    // Surface tint on chord area
    g.setColour(Colour(kSurfaceColour));
    g.fillRect(0, kTopBarH, bounds.getWidth(), kChordH);

    // Divider above piano
    const int meterBottom = chordBottom + kRagaH + kMeterH;
    g.setColour(Colour(kBorderColour));
    g.drawHorizontalLine(meterBottom - 1, 0.0f, static_cast<float>(bounds.getWidth()));

    // FPS overlay (bottom-right, very dim)
    if (fps_ > 0.0)
    {
      char fpsBuf[24];
      std::snprintf(fpsBuf, sizeof(fpsBuf), "%.0f fps", fps_);
      g.setFont(Font(10.0f));
      g.setColour(Colour(0xFF2A2A2Au));
      g.drawText(fpsBuf,
                 bounds.withTrimmedLeft(bounds.getWidth() - 60).withHeight(16).translated(0, bounds.getHeight() - 16),
                 Justification::centredRight, false);
    }
  }

  void JamStationComponent::resized()
  {
    const int w = getWidth();
    int y = 0;

    // ---- Top bar ------------------------------------------------------------
    titleLabel_.setBounds(12, y + 10, 280, kTopBarH - 16);
    midiDeviceBox_.setBounds(300, y + 8, 250, kTopBarH - 16);
    midiStatusLabel_.setBounds(w - 340, y + 8, 190, kTopBarH - 16);
    latencyLabel_.setBounds(w - 145, y + 8, 140, kTopBarH - 16);
    y += kTopBarH;

    // ---- Chord area ---------------------------------------------------------
    chordDisplay_.setBounds(0, y, w, kChordH);
    y += kChordH;

    // ---- Raga area (forbidden warning overlays here) -------------------------
    ragaDisplay_.setBounds(0, y, w, kRagaH);
    forbiddenWarning_.setBounds(w / 2 - 260, y + kRagaH - 60, 520, 52);
    y += kRagaH;

    // ---- Confidence meter ---------------------------------------------------
    confidenceMeter_.setBounds(24, y + 6, w - 48, kMeterH - 12);
    y += kMeterH;

    // ---- Piano keys ---------------------------------------------------------
    pianoKeys_.setBounds(w / 2 - 300, y + 8, 600, kPianoH - 16);
    y += kPianoH;

    // ---- Status bar ---------------------------------------------------------
    statusLabel_.setBounds(16, y + 18, w - 32, kStatusH - 24);
  }

  // ============================================================================
  // JamStationWindow
  // ============================================================================

  JamStationWindow::JamStationWindow(const juce::String &title,
                                     samvad::UIMessageQueue *queue,
                                     samvad::Engine *engine)
      : DocumentWindow(title,
                       Colour(0xFF0D0D0Du),
                       DocumentWindow::allButtons)
  {
    content_ = std::make_unique<JamStationComponent>(queue);
    content_->setEngine(engine);

    setUsingNativeTitleBar(true);
    setContentOwned(content_.release(), true);
    setResizable(true, true);
    setResizeLimits(900, 550, 2560, 1600);
    centreWithSize(1200, 700);
    setVisible(true);
  }

  void JamStationWindow::closeButtonPressed()
  {
    JUCEApplication::getInstance()->systemRequestedQuit();
  }

  JamStationComponent &JamStationWindow::getContentComponent()
  {
    return *dynamic_cast<JamStationComponent *>(
        juce::DocumentWindow::getContentComponent());
  }

} // namespace samvad::ui
