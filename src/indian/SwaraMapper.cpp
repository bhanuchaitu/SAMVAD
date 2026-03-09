// ============================================================================
// SAMVAD — SwaraMapper.cpp  (Phase 2)
// 12-TET → 22-shruti context-aware mapping
// ============================================================================
#include "samvad/indian/SwaraMapper.h"
#include <cmath>
#include <limits>

namespace samvad
{

    SwaraMapper::SwaraMapper(PitchClass tonic)
        : tonic_(tonic)
    {
    }

    void SwaraMapper::setTonic(PitchClass tonic)
    {
        tonic_ = tonic;
    }

    void SwaraMapper::setActiveRaga(const RagaDefinition *raga)
    {
        activeRaga_ = raga;
    }

    // ---- Basic mapping ------------------------------------------------------

    Swara SwaraMapper::fromPitchClass(PitchClass pc) const
    {
        int semitones = ((static_cast<int>(pc) - static_cast<int>(tonic_)) % 12 + 12) % 12;
        Swara base = kSemitoneToSwara[static_cast<size_t>(semitones)];

        // Context-aware disambiguation: prefer the swara that appears in the
        // active raga's aroha / avaroha when two swaras share a semitone slot.
        if (activeRaga_)
        {
            // Only semitone 2 is ambiguous (ri vs Ri), 3 (ga vs Ga), etc.
            // kSemitoneToSwara already picks a default; override when the
            // raga contains the other variant and NOT the default.
            if (!activeRaga_->hasSwara(base))
            {
                // Try the adjacent shruti variant
                // (each ambiguous slot has one komal and one shuddh)
                static const std::pair<Swara, Swara> variants[] = {
                    {Swara::ri, Swara::Ri},
                    {Swara::ga, Swara::Ga},
                    {Swara::dha, Swara::Dha},
                    {Swara::ni, Swara::Ni}};
                for (auto &[a, b] : variants)
                {
                    if (base == a && activeRaga_->hasSwara(b))
                        return b;
                    if (base == b && activeRaga_->hasSwara(a))
                        return a;
                }
            }
        }
        return base;
    }

    Swara SwaraMapper::fromMidiNote(uint8_t midiNote) const
    {
        auto pc = static_cast<PitchClass>(midiNote % NUM_PITCH_CLASSES);
        return fromPitchClass(pc);
    }

    PitchClass SwaraMapper::toPitchClass(Swara swara) const
    {
        int semitones = static_cast<int>(swara);
        int pc = (static_cast<int>(tonic_) + semitones) % 12;
        return static_cast<PitchClass>(pc);
    }

    uint8_t SwaraMapper::toMidiNote(Swara swara, int octave) const
    {
        // C4 = MIDI 60
        int tonicMidi = 12 + static_cast<int>(tonic_); // octave 0 base
        int note = tonicMidi + 12 * octave + static_cast<int>(swara);
        return static_cast<uint8_t>(std::clamp(note, 0, 127));
    }

    // ---- Shruti (22-tone) mapping -------------------------------------------

    SwaraWithShruti SwaraMapper::fromPitchClassWithBend(
        PitchClass pc, float pitchBendCents) const
    {
        // Compute cents from Sa
        float semitonesFromTonic =
            static_cast<float>((static_cast<int>(pc) - static_cast<int>(tonic_) + 12) % 12);
        float centsFromSa = semitonesFromTonic * 100.0f + pitchBendCents;

        // Find nearest shruti
        float bestDist = std::numeric_limits<float>::max();
        Shruti bestShruti = Shruti::Sa;
        for (int i = 0; i < 22; ++i)
        {
            float dist = std::fabs(kShrutiCents[static_cast<size_t>(i)] - centsFromSa);
            if (dist < bestDist)
            {
                bestDist = dist;
                bestShruti = static_cast<Shruti>(i);
            }
        }

        // Resolve Shruti → Swara
        static const Swara shrutiSwara[22] = {
            Swara::Sa, Swara::ri, Swara::ri, Swara::Ri, Swara::Ri,
            Swara::ga, Swara::ga, Swara::Ga, Swara::Ga, Swara::Ma,
            Swara::Ma, Swara::ma, Swara::ma, Swara::Pa, Swara::dha,
            Swara::dha, Swara::Dha, Swara::Dha, Swara::ni, Swara::ni,
            Swara::Ni, Swara::Ni};

        SwaraWithShruti result;
        result.shruti = bestShruti;
        result.swara = shrutiSwara[static_cast<int>(bestShruti)];
        result.cents = kShrutiCents[static_cast<int>(bestShruti)];
        return result;
    }

    // ---- Sequence helpers --------------------------------------------------

    std::vector<Swara> SwaraMapper::toSwaraSequence(
        const std::vector<uint8_t> &midiNotes) const
    {
        std::vector<Swara> out;
        out.reserve(midiNotes.size());
        for (auto n : midiNotes)
            out.push_back(fromMidiNote(n));
        return out;
    }

    SwaraMapper::Direction SwaraMapper::detectDirection(
        const std::vector<Swara> &seq)
    {
        if (seq.size() < 2)
            return Direction::Static;
        int up = 0, down = 0;
        for (size_t i = 1; i < seq.size(); ++i)
        {
            int a = static_cast<int>(seq[i - 1]);
            int b = static_cast<int>(seq[i]);
            if (b > a)
                ++up;
            else if (b < a)
                ++down;
        }
        if (up == 0 && down == 0)
            return Direction::Static;
        if (down == 0)
            return Direction::Ascending;
        if (up == 0)
            return Direction::Descending;
        return Direction::Mixed;
    }

    // ---- Name helpers ------------------------------------------------------

    std::string SwaraMapper::getSwaraName(Swara swara)
    {
        static const char *names[] = {
            "Shadja", "Komal Rishabh", "Shuddh Rishabh",
            "Komal Gandhar", "Shuddh Gandhar", "Shuddh Madhyam",
            "Teevra Madhyam", "Pancham", "Komal Dhaivat",
            "Shuddh Dhaivat", "Komal Nishad", "Shuddh Nishad"};
        return names[static_cast<int>(swara)];
    }

    std::string SwaraMapper::getSwaraAbbrev(Swara swara)
    {
        static const char *abbrevs[] = {
            "Sa", "ri", "Ri", "ga", "Ga", "Ma",
            "ma", "Pa", "dha", "Dha", "ni", "Ni"};
        return abbrevs[static_cast<int>(swara)];
    }

    std::string SwaraMapper::getShrutiName(Shruti sh)
    {
        static const char *names[22] = {
            "Sa", "ri1", "ri2", "Ri1", "Ri2",
            "ga1", "ga2", "Ga1", "Ga2", "Ma1",
            "Ma2", "ma1", "ma2", "Pa", "dha1",
            "dha2", "Dha1", "Dha2", "ni1", "ni2",
            "Ni1", "Ni2"};
        return names[static_cast<int>(sh)];
    }

    float SwaraMapper::getShrutiCents(Shruti sh)
    {
        return kShrutiCents[static_cast<int>(sh)];
    }

} // namespace samvad
