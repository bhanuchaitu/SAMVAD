// ============================================================================
// SAMVAD — MIDI Input Handler
// Wraps JUCE MIDI input for real-time note event capture
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <functional>
#include <vector>
#include <string>

namespace samvad
{

    using MidiEventCallback = std::function<void(const NoteEvent &)>;

    /// MIDI Input Handler — manages MIDI device connections and note event dispatch.
    class MidiInputHandler : public juce::MidiInputCallback
    {
    public:
        MidiInputHandler();
        ~MidiInputHandler() override;

        /// Get list of available MIDI input devices.
        [[nodiscard]] std::vector<std::string> getAvailableDevices() const;

        /// Open a MIDI input device by index.
        bool openDevice(int deviceIndex);

        /// Open a MIDI input device by name.
        bool openDevice(const std::string &deviceName);

        /// Close the currently open device.
        void closeDevice();

        /// Is a device currently open?
        [[nodiscard]] bool isDeviceOpen() const;

        /// Get the name of the currently open device.
        [[nodiscard]] std::string getCurrentDeviceName() const;

        /// Register callback for note events.
        void setNoteEventCallback(MidiEventCallback callback);

    private:
        // juce::MidiInputCallback override
        void handleIncomingMidiMessage(juce::MidiInput *source,
                                       const juce::MidiMessage &message) override;

        std::unique_ptr<juce::MidiInput> midiInput_;
        MidiEventCallback callback_;
        std::string currentDeviceName_;
        double startTime_ = 0.0;
    };

} // namespace samvad
