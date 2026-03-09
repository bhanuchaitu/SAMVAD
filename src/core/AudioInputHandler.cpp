// ============================================================================
// SAMVAD — AudioInputHandler.cpp
// Audio input device wrapper (for future pitch detection)
// ============================================================================
#include "samvad/core/AudioInputHandler.h"

namespace samvad
{

    AudioInputHandler::AudioInputHandler() = default;

    AudioInputHandler::~AudioInputHandler()
    {
        closeDevice();
    }

    std::vector<std::string> AudioInputHandler::getAvailableDevices() const
    {
        std::vector<std::string> names;
        auto *deviceType = deviceManager_.getCurrentDeviceTypeObject();
        if (deviceType)
        {
            auto deviceNames = deviceType->getDeviceNames(true); // input devices
            for (const auto &name : deviceNames)
            {
                names.push_back(name.toStdString());
            }
        }
        return names;
    }

    bool AudioInputHandler::openDevice(const std::string &deviceName,
                                       double sampleRate, int bufferSize)
    {
        (void)bufferSize;
        closeDevice();

        juce::String error = deviceManager_.initialise(
            1,       // numInputChannelsNeeded
            0,       // numOutputChannelsNeeded
            nullptr, // savedState
            true,    // selectDefaultDeviceOnFailure
            juce::String(deviceName),
            nullptr // preferredSetupOptions
        );

        if (error.isNotEmpty())
            return false;

        deviceManager_.addAudioCallback(this);
        currentSampleRate_ = sampleRate;
        return true;
    }

    void AudioInputHandler::closeDevice()
    {
        deviceManager_.removeAudioCallback(this);
        deviceManager_.closeAudioDevice();
    }

    void AudioInputHandler::setAudioCallback(AudioCallback callback)
    {
        audioCallback_ = std::move(callback);
    }

    void AudioInputHandler::audioDeviceIOCallbackWithContext(
        const float *const *inputChannelData,
        int numInputChannels,
        float *const * /*outputChannelData*/,
        int /*numOutputChannels*/,
        int numSamples,
        const juce::AudioIODeviceCallbackContext & /*context*/)
    {

        if (audioCallback_ && numInputChannels > 0 && inputChannelData[0])
        {
            audioCallback_(inputChannelData[0], numSamples, currentSampleRate_);
        }
    }

    void AudioInputHandler::audioDeviceStopped()
    {
        // Nothing to clean up
    }

    void AudioInputHandler::audioDeviceAboutToStart(juce::AudioIODevice *device)
    {
        if (device)
        {
            currentSampleRate_ = device->getCurrentSampleRate();
        }
    }

} // namespace samvad
