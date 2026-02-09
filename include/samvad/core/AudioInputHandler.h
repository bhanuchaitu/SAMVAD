// ============================================================================
// SAMVAD — Audio Input Handler
// Handles audio input for pitch detection (future use)
// ============================================================================
#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <functional>
#include <vector>
#include <string>

namespace samvad
{

    /// Handles audio input for future pitch detection features.
    class AudioInputHandler : public juce::AudioIODeviceCallback
    {
    public:
        using AudioCallback = std::function<void(const float *, int numSamples, double sampleRate)>;

        AudioInputHandler();
        ~AudioInputHandler() override;

        // Non-copyable
        AudioInputHandler(const AudioInputHandler &) = delete;
        AudioInputHandler &operator=(const AudioInputHandler &) = delete;

        /// Get available audio input devices.
        std::vector<std::string> getAvailableDevices() const;

        /// Open an audio input device.
        bool openDevice(const std::string &deviceName, double sampleRate = 44100.0, int bufferSize = 512);

        /// Close the current device.
        void closeDevice();

        /// Set callback for audio data.
        void setAudioCallback(AudioCallback callback);

        // juce::AudioIODeviceCallback overrides
        void audioDeviceIOCallbackWithContext(const float *const *inputChannelData,
                                              int numInputChannels,
                                              float *const *outputChannelData,
                                              int numOutputChannels,
                                              int numSamples,
                                              const juce::AudioIODeviceCallbackContext &context) override;
        void audioDeviceStopped() override;
        void audioDeviceAboutToStart(juce::AudioIODevice *device) override;

    private:
        juce::AudioDeviceManager deviceManager_;
        AudioCallback audioCallback_;
        double currentSampleRate_ = 44100.0;
    };

} // namespace samvad
