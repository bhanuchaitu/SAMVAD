// ============================================================================
// SAMVAD — MidiInputHandler.cpp
// JUCE MIDI input device wrapper
// ============================================================================
#include "samvad/core/MidiInputHandler.h"

namespace samvad
{

    MidiInputHandler::MidiInputHandler()
        : startTime_(juce::Time::getMillisecondCounterHiRes() / 1000.0)
    {
    }

    MidiInputHandler::~MidiInputHandler()
    {
        closeDevice();
    }

    std::vector<std::string> MidiInputHandler::getAvailableDevices() const
    {
        std::vector<std::string> names;
        auto devices = juce::MidiInput::getAvailableDevices();
        names.reserve(static_cast<size_t>(devices.size()));
        for (const auto &d : devices)
        {
            names.push_back(d.name.toStdString());
        }
        return names;
    }

    bool MidiInputHandler::openDevice(int deviceIndex)
    {
        closeDevice();
        auto devices = juce::MidiInput::getAvailableDevices();
        if (deviceIndex < 0 || deviceIndex >= devices.size())
            return false;

        auto device = juce::MidiInput::openDevice(devices[deviceIndex].identifier, this);
        if (!device)
            return false;

        currentDeviceName_ = devices[deviceIndex].name.toStdString();
        midiInput_ = std::move(device);
        midiInput_->start();
        return true;
    }

    bool MidiInputHandler::openDevice(const std::string &deviceName)
    {
        auto devices = juce::MidiInput::getAvailableDevices();
        for (int i = 0; i < devices.size(); ++i)
        {
            if (devices[i].name.toStdString() == deviceName)
            {
                return openDevice(i);
            }
        }
        return false;
    }

    void MidiInputHandler::closeDevice()
    {
        if (midiInput_)
        {
            midiInput_->stop();
            midiInput_.reset();
        }
        currentDeviceName_.clear();
    }

    bool MidiInputHandler::isDeviceOpen() const
    {
        return midiInput_ != nullptr;
    }

    std::string MidiInputHandler::getCurrentDeviceName() const
    {
        return currentDeviceName_;
    }

    void MidiInputHandler::setNoteEventCallback(MidiEventCallback callback)
    {
        callback_ = std::move(callback);
    }

    void MidiInputHandler::handleIncomingMidiMessage(juce::MidiInput * /*source*/,
                                                     const juce::MidiMessage &message)
    {
        if (!callback_)
            return;

        // Convert JUCE MIDI message to our NoteEvent
        if (message.isNoteOn() || message.isNoteOff())
        {
            NoteEvent event;
            event.note = static_cast<uint8_t>(message.getNoteNumber());
            event.velocity = static_cast<uint8_t>(message.getVelocity());
            event.isNoteOn = message.isNoteOn() && event.velocity > 0;
            event.timestamp = juce::Time::getMillisecondCounterHiRes() / 1000.0 - startTime_;
            event.channel = static_cast<uint8_t>(message.getChannel() - 1); // JUCE is 1-based

            callback_(event);
        }
    }

} // namespace samvad
