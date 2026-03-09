// ============================================================================
// SAMVAD — Jam Station Application Entry Point (Phase 3.5)
// Mode 1: Live Performance HUD — real-time chord + raga detection
// ============================================================================
#include "samvad/ui/JamStationComponent.h"

#include "samvad/core/Engine.h"
#include "samvad/core/MidiInputHandler.h"
#include "samvad/core/UIMessageQueue.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

// ============================================================================
// JamStationApplication
// ============================================================================

class JamStationApplication final : public juce::JUCEApplication
{
public:
  JamStationApplication() = default;

  // ---- JUCEApplication -------------------------------------------------------
  const juce::String getApplicationName() override { return "SAMVAD Jam Station"; }
  const juce::String getApplicationVersion() override { return "0.1.0"; }
  bool moreThanOneInstanceAllowed() override { return true; }

  void initialise(const juce::String & /*commandLine*/) override
  {
    // ---- Engine + message queue ----------------------------------------
    uiQueue_ = std::make_unique<samvad::UIMessageQueue>(8192);
    engine_ = std::make_unique<samvad::Engine>();
    engine_->setUIMessageQueue(uiQueue_.get());

    samvad::EngineConfig cfg;
    engine_->initialize(cfg);

    // ---- Detection callback → push to queue ----------------------------
    engine_->setDetectionCallback([this](const samvad::DetectionResult &result)
                                  {
            samvad::UIChordUpdate cu;
            cu.chord      = result.chord;
            cu.confidence = result.chord.confidence;
            cu.latencyMs  = result.latencyMs;
            uiQueue_->push(cu);

            samvad::UIConfidenceUpdate conf;
            conf.westernConfidence = result.chord.confidence;
            conf.indianConfidence  = result.raga.candidates.empty() ? 0.0f
                                      : result.raga.candidates[0].confidence;
            conf.isStable          = result.chord.confidence >= 0.45f;
            uiQueue_->push(conf); });

    // ---- Main window ---------------------------------------------------
    mainWindow_ = std::make_unique<samvad::ui::JamStationWindow>(
        getApplicationName(),
        uiQueue_.get(),
        engine_.get());

    // Populate MIDI device list
    populateMidiDevices();

    // ---- MIDI handler --------------------------------------------------
    midiHandler_ = std::make_unique<samvad::MidiInputHandler>();
    midiHandler_->setNoteEventCallback(
        [this](const samvad::NoteEvent &ev)
        {
          engine_->processNoteEvent(ev);

          // Forward active note state update
          // (Engine pushes UINotesUpdate internally via queue)
        });

    // Auto-open first available device
    auto devices = midiHandler_->getAvailableDevices();
    if (!devices.empty())
      tryOpenMidiDevice(0);
  }

  void shutdown() override
  {
    if (engine_)
      engine_->stop();
    if (midiHandler_)
      midiHandler_->closeDevice();

    mainWindow_.reset();
    engine_.reset();
    uiQueue_.reset();
    midiHandler_.reset();
  }

  void systemRequestedQuit() override
  {
    quit();
  }

  void anotherInstanceStarted(const juce::String & /*commandLine*/) override {}

private:
  void populateMidiDevices()
  {
    if (!mainWindow_ || !midiHandler_)
      return;

    auto devices = midiHandler_->getAvailableDevices();
    juce::StringArray names;
    for (const auto &d : devices)
      names.add(d);

    mainWindow_->getContentComponent().refreshMidiDeviceList(names);
  }

  void tryOpenMidiDevice(int index)
  {
    if (!midiHandler_ || !engine_)
      return;

    if (midiHandler_->openDevice(index))
    {
      engine_->start();

      const auto deviceName = midiHandler_->getCurrentDeviceName();
      samvad::UIMidiStatus ms;
      ms.connected = true;
      ms.deviceName = deviceName;
      uiQueue_->push(ms);

      samvad::UIStatusMessage status;
      status.level = samvad::UIStatusMessage::Level::Info;
      status.message = "Connected: " + deviceName + "  — Engine running";
      uiQueue_->push(status);
    }
    else
    {
      samvad::UIMidiStatus ms;
      ms.connected = false;
      ms.deviceName = "";
      uiQueue_->push(ms);

      samvad::UIStatusMessage status;
      status.level = samvad::UIStatusMessage::Level::Warning;
      status.message = "No MIDI device connected — open one via the device selector";
      uiQueue_->push(status);
    }
  }

  std::unique_ptr<samvad::UIMessageQueue> uiQueue_;
  std::unique_ptr<samvad::Engine> engine_;
  std::unique_ptr<samvad::MidiInputHandler> midiHandler_;
  std::unique_ptr<samvad::ui::JamStationWindow> mainWindow_;
};

// ============================================================================
// JUCE entry-point macro
// ============================================================================
START_JUCE_APPLICATION(JamStationApplication)
