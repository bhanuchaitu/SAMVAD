// ============================================================================
// SAMVAD — Swara Mapper
// Maps pitch classes to swaras relative to the tonic
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <optional>
#include <array>
#include <string>

namespace samvad
{

    /// Maps between Western pitch classes and Indian swaras relative to a tonic.
    class SwaraMapper
    {
    public:
        explicit SwaraMapper(PitchClass tonic = PitchClass::C);

        /// Set the tonic note.
        void setTonic(PitchClass tonic);

        /// Get the current tonic.
        [[nodiscard]] PitchClass getTonic() const;

        /// Map a MIDI note number to a Swara.
        [[nodiscard]] Swara fromMidiNote(uint8_t midiNote) const;

        /// Map a PitchClass to a Swara.
        [[nodiscard]] Swara fromPitchClass(PitchClass pc) const;

        /// Map a Swara back to a PitchClass (given current tonic).
        [[nodiscard]] PitchClass toPitchClass(Swara swara) const;

        /// Get display name for a swara.
        [[nodiscard]] static std::string getSwaraName(Swara swara);

        /// Get abbreviated name (Sa, ri, Ri, ga, Ga, Ma, ma, Pa, dha, Dha, ni, Ni).
        [[nodiscard]] static std::string getSwaraAbbrev(Swara swara);

    private:
        PitchClass tonic_;
        // Semitone offset from tonic -> Swara mapping
        static constexpr std::array<Swara, 12> kSemitoneToSwara = {
            Swara::Sa,  // 0
            Swara::ri,  // 1 (komal re)
            Swara::Ri,  // 2 (shuddh re)
            Swara::ga,  // 3 (komal ga)
            Swara::Ga,  // 4 (shuddh ga)
            Swara::Ma,  // 5 (shuddh ma)
            Swara::ma,  // 6 (teevra ma)
            Swara::Pa,  // 7
            Swara::dha, // 8 (komal dha)
            Swara::Dha, // 9 (shuddh dha)
            Swara::ni,  // 10 (komal ni)
            Swara::Ni   // 11 (shuddh ni)
        };
    };

} // namespace samvad
