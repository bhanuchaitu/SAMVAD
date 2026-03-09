// ============================================================================
// SAMVAD â€” GamakaDetector.cpp  (Phase 2)
// Classifies all 6 gamaka types from pitch-bend + note events
// ============================================================================
#include "samvad/indian/GamakaDetector.h"
#include <algorithm>
#include <cmath>

namespace samvad
{

    GamakaDetector::GamakaDetector() = default;
    GamakaDetector::~GamakaDetector() = default;

    // ---- Configuration -------------------------------------------------------

    void GamakaDetector::setSensitivity(float s)
    {
        sensitivity_ = std::clamp(s, 0.0f, 1.0f);
    }

    void GamakaDetector::setMinKampitaOscillations(int n)
    {
        minKampitaOscil_ = std::max(1, n);
    }

    void GamakaDetector::setGlideThresholdCents(float c)
    {
        glideThresholdCents_ = std::max(10.0f, c);
    }

    // ---- Input ---------------------------------------------------------------

    void GamakaDetector::processNote(const NoteEvent &event)
    {
        recentNotes_.push_back(event);
        if (recentNotes_.size() > kMaxNotes)
            recentNotes_.pop_front();

        Swara base = static_cast<Swara>(static_cast<int>(event.pitchClass()));

        // Nokku (stressed touch): high-velocity spike.
        // Needs only the current note — must be checked before the size guard.
        if (auto g = detectNokku(event, base))
            pendingGamakas_.push_back(std::move(*g));

        if (recentNotes_.size() < 2)
            return;

        // Kan (grace note): very short previous note before current
        if (auto g = detectKan(recentNotes_, base))
            pendingGamakas_.push_back(std::move(*g));

        // Jaru (slide): consecutive note sequence in one direction
        if (recentNotes_.size() >= 4)
        {
            Swara from = static_cast<Swara>(
                static_cast<int>(recentNotes_.front().pitchClass()));
            if (auto g = detectJaru(recentBends_, from, base))
                pendingGamakas_.push_back(std::move(*g));
        }
    }

    void GamakaDetector::processPitchBend(const PitchBendEvent &bend)
    {
        recentBends_.push_back(bend);
        if (recentBends_.size() > kMaxBends)
            recentBends_.pop_front();

        if (recentNotes_.empty() || recentBends_.size() < 4)
            return;

        Swara base = static_cast<Swara>(
            static_cast<int>(recentNotes_.back().pitchClass()));

        // Kampita: rapid oscillation around base pitch
        if (auto g = detectKampita(recentBends_, base))
            pendingGamakas_.push_back(std::move(*g));

        // Andolan: slow oscillation
        if (auto g = detectAndolan(recentBends_, base))
            pendingGamakas_.push_back(std::move(*g));

        // Meend: smooth glide between two swaras
        if (!recentNotes_.empty())
        {
            Swara from = base;
            // Target is the note that follows big pitch bend
            float totalBend = recentBends_.back().centsFromBase;
            if (std::fabs(totalBend) >= glideThresholdCents_)
            {
                int targetSemi = static_cast<int>(base) + static_cast<int>(std::round(totalBend / 100.0f));
                targetSemi = std::clamp(targetSemi, 0, 11);
                Swara to = static_cast<Swara>(targetSemi);
                if (auto g = detectMeend(recentBends_, from, to))
                    pendingGamakas_.push_back(std::move(*g));
            }
        }
    }

    // ---- Consumer ------------------------------------------------------------

    std::vector<GamakaEvent> GamakaDetector::consume()
    {
        std::vector<GamakaEvent> res;
        std::swap(res, pendingGamakas_);
        return res;
    }

    const std::vector<GamakaEvent> &GamakaDetector::peek() const
    {
        return pendingGamakas_;
    }

    bool GamakaDetector::isActive() const
    {
        return !pendingGamakas_.empty();
    }

    void GamakaDetector::reset()
    {
        recentNotes_.clear();
        recentBends_.clear();
        pendingGamakas_.clear();
    }

    // ---- Detection algorithms -----------------------------------------------

    std::optional<GamakaEvent> GamakaDetector::detectKampita(
        const std::deque<PitchBendEvent> &bends, Swara base) const
    {
        if (bends.size() < 6)
            return std::nullopt;

        // Count zero-crossings in the last N bend events
        int crossings = 0;
        float threshold = 15.0f * (1.0f - sensitivity_ * 0.5f);
        float prev = bends[0].centsFromBase;
        for (size_t i = 1; i < bends.size(); ++i)
        {
            float cur = bends[i].centsFromBase;
            if ((prev > threshold && cur < -threshold) ||
                (prev < -threshold && cur > threshold))
                ++crossings;
            prev = cur;
        }

        if (crossings < minKampitaOscil_ * 2)
            return std::nullopt;

        double dur = bends.back().timestamp - bends.front().timestamp;
        // Kampita: fast (>2 Hz), Andolan: slow (<0.6 Hz)
        if (dur < 0.01 || (crossings / dur) < 1.5)
            return std::nullopt;

        GamakaEvent g;
        g.type = GamakaType::Kampita;
        g.baseSwara = base;
        g.targetSwara = base;
        g.intensity = std::min(1.0f, static_cast<float>(crossings) / 8.0f);
        g.startTime = bends.front().timestamp;
        g.duration = dur;
        return g;
    }

    std::optional<GamakaEvent> GamakaDetector::detectAndolan(
        const std::deque<PitchBendEvent> &bends, Swara base) const
    {
        if (bends.size() < 6)
            return std::nullopt;

        double dur = bends.back().timestamp - bends.front().timestamp;
        if (dur < 0.5)
            return std::nullopt; // need at least 500ms

        float threshold = 20.0f;
        int crossings = 0;
        float prev = bends[0].centsFromBase;
        for (size_t i = 1; i < bends.size(); ++i)
        {
            float cur = bends[i].centsFromBase;
            if ((prev > threshold && cur < -threshold) ||
                (prev < -threshold && cur > threshold))
                ++crossings;
            prev = cur;
        }

        double rate = (dur > 0) ? (crossings / dur) : 0.0;
        if (rate > 1.0 || crossings < 1)
            return std::nullopt; // too fast â†’ kampita

        GamakaEvent g;
        g.type = GamakaType::Andolan;
        g.baseSwara = base;
        g.targetSwara = base;
        g.intensity = std::min(1.0f, static_cast<float>(crossings) / 4.0f);
        g.startTime = bends.front().timestamp;
        g.duration = dur;
        return g;
    }

    std::optional<GamakaEvent> GamakaDetector::detectJaru(
        const std::deque<PitchBendEvent> & /*bends*/,
        Swara from, Swara to) const
    {
        if (recentNotes_.size() < 4)
            return std::nullopt;

        // Check last 4 notes for consistent interval direction
        auto it = recentNotes_.end();
        const NoteEvent &n3 = *std::prev(it, 1);
        const NoteEvent &n2 = *std::prev(it, 2);
        const NoteEvent &n1 = *std::prev(it, 3);
        const NoteEvent &n0 = *std::prev(it, 4);

        int d1 = static_cast<int>(n1.note) - static_cast<int>(n0.note);
        int d2 = static_cast<int>(n2.note) - static_cast<int>(n1.note);
        int d3 = static_cast<int>(n3.note) - static_cast<int>(n2.note);

        if (d1 == 0 || d2 == 0 || d3 == 0)
            return std::nullopt;
        bool sameDir = ((d1 > 0) == (d2 > 0)) && ((d2 > 0) == (d3 > 0));
        if (!sameDir)
            return std::nullopt;

        bool smallIntervals = std::abs(d1) <= 3 && std::abs(d2) <= 3 && std::abs(d3) <= 3;
        if (!smallIntervals)
            return std::nullopt;

        double dur = n3.timestamp - n0.timestamp;
        if (dur > 0.8)
            return std::nullopt;

        GamakaEvent g;
        g.type = GamakaType::Jaru;
        g.baseSwara = from;
        g.targetSwara = to;
        g.intensity = static_cast<float>(n3.velocity) / 127.0f;
        g.startTime = n0.timestamp;
        g.duration = dur;
        return g;
    }

    std::optional<GamakaEvent> GamakaDetector::detectMeend(
        const std::deque<PitchBendEvent> &bends,
        Swara from, Swara to) const
    {
        if (bends.size() < 4)
            return std::nullopt;

        // Meend: monotonic pitch change (no oscillation)
        bool monotonic = true;
        float first = bends.front().centsFromBase;
        float last = bends.back().centsFromBase;
        float direction = last - first;
        if (std::fabs(direction) < glideThresholdCents_)
            return std::nullopt;

        float prev = first;
        for (size_t i = 1; i < bends.size(); ++i)
        {
            float cur = bends[i].centsFromBase;
            if (direction > 0 && cur < prev - 5.0f)
            {
                monotonic = false;
                break;
            }
            if (direction < 0 && cur > prev + 5.0f)
            {
                monotonic = false;
                break;
            }
            prev = cur;
        }
        if (!monotonic)
            return std::nullopt;

        double dur = bends.back().timestamp - bends.front().timestamp;

        GamakaEvent g;
        g.type = GamakaType::Meend;
        g.baseSwara = from;
        g.targetSwara = to;
        g.deviationCents = direction;
        g.intensity = std::min(1.0f, std::fabs(direction) / 200.0f);
        g.startTime = bends.front().timestamp;
        g.duration = dur;
        return g;
    }

    std::optional<GamakaEvent> GamakaDetector::detectNokku(
        const NoteEvent &ev, Swara base) const
    {
        // Nokku: high velocity note with a quick slight pitch drop,
        // or a loud note followed by a softer repetition.
        if (ev.velocity < static_cast<uint8_t>(100 * sensitivity_))
            return std::nullopt;

        GamakaEvent g;
        g.type = GamakaType::Nokku;
        g.baseSwara = base;
        g.targetSwara = base;
        g.intensity = static_cast<float>(ev.velocity) / 127.0f;
        g.startTime = ev.timestamp;
        g.duration = 0.03;
        return g;
    }

    std::optional<GamakaEvent> GamakaDetector::detectKan(
        const std::deque<NoteEvent> &notes, Swara base) const
    {
        if (notes.size() < 2)
            return std::nullopt;

        const auto &prev = *std::prev(notes.end(), 2);
        const auto &curr = notes.back();

        double noteDuration = curr.timestamp - prev.timestamp;
        // Grace note: < 80ms
        if (noteDuration >= 0.08 || noteDuration < 0.005)
            return std::nullopt;

        Swara prevSwara = static_cast<Swara>(static_cast<int>(prev.pitchClass()));
        if (prevSwara == base)
            return std::nullopt; // same note is not a grace

        GamakaEvent g;
        g.type = GamakaType::Kan;
        g.baseSwara = prevSwara; // the grace note
        g.targetSwara = base;    // the main note
        g.intensity = static_cast<float>(prev.velocity) / 127.0f;
        g.startTime = prev.timestamp;
        g.duration = noteDuration;
        return g;
    }

} // namespace samvad
