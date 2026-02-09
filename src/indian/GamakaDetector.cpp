// ============================================================================
// SAMVAD — GamakaDetector.cpp
// Detects ornamentations from note patterns
// ============================================================================
#include "samvad/indian/GamakaDetector.h"
#include <algorithm>
#include <cmath>

namespace samvad
{

    GamakaDetector::GamakaDetector() = default;
    GamakaDetector::~GamakaDetector() = default;

    void GamakaDetector::processNote(const NoteEvent &event)
    {
        recentNotes_.push_back(event);
        if (recentNotes_.size() > kRecentNotesWindow)
        {
            recentNotes_.erase(recentNotes_.begin());
        }

        if (recentNotes_.size() < 3)
            return;

        // Analyze the last few notes for gamaka patterns
        size_t n = recentNotes_.size();
        const auto &curr = recentNotes_[n - 1];
        const auto &prev = recentNotes_[n - 2];
        const auto &prev2 = recentNotes_[n - 3];

        auto currPC = curr.pitchClass();
        auto prevPC = prev.pitchClass();
        auto prev2PC = prev2.pitchClass();

        // Kampita detection: oscillation between two adjacent notes
        // Pattern: A-B-A where B is 1-2 semitones from A
        if (currPC == prev2PC && currPC != prevPC)
        {
            int interval = std::abs(static_cast<int>(currPC) - static_cast<int>(prevPC));
            if (interval <= 2 || interval >= 10)
            { // account for wrap-around
                double duration = curr.timestamp - prev2.timestamp;
                if (duration < 0.5 && duration > 0.05)
                { // Quick oscillation
                    float intensity = static_cast<float>(curr.velocity + prev.velocity) / 254.0f;
                    if (intensity >= sensitivity_ * 0.5f)
                    {
                        GamakaEvent gamaka;
                        gamaka.type = GamakaType::Kampita;
                        gamaka.baseSwara = static_cast<Swara>(static_cast<int>(currPC));
                        gamaka.targetSwara = static_cast<Swara>(static_cast<int>(prevPC));
                        gamaka.intensity = intensity;
                        gamaka.startTime = prev2.timestamp;
                        gamaka.duration = duration;
                        pendingGamakas_.push_back(gamaka);
                    }
                }
            }
        }

        // Jaru (slide) detection: consecutive semitone movement
        if (n >= 4)
        {
            const auto &prev3 = recentNotes_[n - 4];
            int d1 = static_cast<int>(prev2.note) - static_cast<int>(prev3.note);
            int d2 = static_cast<int>(prev.note) - static_cast<int>(prev2.note);
            int d3 = static_cast<int>(curr.note) - static_cast<int>(prev.note);

            // All intervals are the same direction and small (1-2 semitones)
            if (d1 != 0 && d2 != 0 && d3 != 0 &&
                ((d1 > 0) == (d2 > 0)) && ((d2 > 0) == (d3 > 0)) &&
                std::abs(d1) <= 2 && std::abs(d2) <= 2 && std::abs(d3) <= 2)
            {

                double duration = curr.timestamp - prev3.timestamp;
                if (duration < 0.8)
                {
                    GamakaEvent gamaka;
                    gamaka.type = GamakaType::Jaru;
                    gamaka.baseSwara = static_cast<Swara>(static_cast<int>(prev3.pitchClass()));
                    gamaka.targetSwara = static_cast<Swara>(static_cast<int>(currPC));
                    gamaka.intensity = static_cast<float>(curr.velocity) / 127.0f;
                    gamaka.startTime = prev3.timestamp;
                    gamaka.duration = duration;
                    pendingGamakas_.push_back(gamaka);
                }
            }
        }

        // Kan (grace note) detection: very short note before a target
        if (n >= 2)
        {
            double noteDuration = curr.timestamp - prev.timestamp;
            if (noteDuration < 0.08 && noteDuration > 0.01)
            {
                // Previous note was very short — it's a grace note
                GamakaEvent gamaka;
                gamaka.type = GamakaType::Kan;
                gamaka.baseSwara = static_cast<Swara>(static_cast<int>(currPC));
                gamaka.targetSwara = static_cast<Swara>(static_cast<int>(prevPC));
                gamaka.intensity = static_cast<float>(prev.velocity) / 127.0f;
                gamaka.startTime = prev.timestamp;
                gamaka.duration = noteDuration;
                pendingGamakas_.push_back(gamaka);
            }
        }
    }

    std::vector<GamakaEvent> GamakaDetector::consume()
    {
        std::vector<GamakaEvent> result;
        std::swap(result, pendingGamakas_);
        return result;
    }

    bool GamakaDetector::isActive() const
    {
        return !pendingGamakas_.empty();
    }

    void GamakaDetector::reset()
    {
        pendingGamakas_.clear();
        recentNotes_.clear();
    }

    void GamakaDetector::setSensitivity(float sensitivity)
    {
        sensitivity_ = std::max(0.0f, std::min(1.0f, sensitivity));
    }

} // namespace samvad
