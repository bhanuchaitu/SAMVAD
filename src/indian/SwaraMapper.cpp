// ============================================================================
// SAMVAD — SwaraMapper.cpp
// Maps pitch classes to swaras relative to the tonic
// ============================================================================
#include "samvad/indian/SwaraMapper.h"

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

    PitchClass SwaraMapper::getTonic() const
    {
        return tonic_;
    }

    Swara SwaraMapper::fromMidiNote(uint8_t midiNote) const
    {
        auto pc = static_cast<PitchClass>(midiNote % NUM_PITCH_CLASSES);
        return fromPitchClass(pc);
    }

    Swara SwaraMapper::fromPitchClass(PitchClass pc) const
    {
        int semitones = ((static_cast<int>(pc) - static_cast<int>(tonic_)) % 12 + 12) % 12;
        return kSemitoneToSwara[static_cast<size_t>(semitones)];
    }

    PitchClass SwaraMapper::toPitchClass(Swara swara) const
    {
        int semitones = static_cast<int>(swara);
        int pc = (static_cast<int>(tonic_) + semitones) % 12;
        return static_cast<PitchClass>(pc);
    }

    std::string SwaraMapper::getSwaraName(Swara swara)
    {
        static const char *names[] = {
            "Shadja",         // Sa
            "Komal Rishabh",  // ri
            "Shuddh Rishabh", // Ri
            "Komal Gandhar",  // ga
            "Shuddh Gandhar", // Ga
            "Shuddh Madhyam", // Ma
            "Teevra Madhyam", // ma
            "Pancham",        // Pa
            "Komal Dhaivat",  // dha
            "Shuddh Dhaivat", // Dha
            "Komal Nishad",   // ni
            "Shuddh Nishad"   // Ni
        };
        return names[static_cast<int>(swara)];
    }

    std::string SwaraMapper::getSwaraAbbrev(Swara swara)
    {
        static const char *abbrevs[] = {
            "Sa", "ri", "Ri", "ga", "Ga", "Ma",
            "ma", "Pa", "dha", "Dha", "ni", "Ni"};
        return abbrevs[static_cast<int>(swara)];
    }

} // namespace samvad
