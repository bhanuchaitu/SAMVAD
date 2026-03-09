// ============================================================================
// SAMVAD — Swara Mapper (Phase 2)
// 12-TET → 22-shruti context-aware mapping
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include "samvad/indian/RagaDatabase.h"
#include <optional>
#include <array>
#include <string>
#include <vector>

namespace samvad
{

    // =========================================================================
    // 22-Shruti system (approximate cents from Sa)
    // =========================================================================

    enum class Shruti : uint8_t
    {
        Sa = 0,    //   0  cents
        ri1 = 1,   //  90  cents (Dipta / Komal Re tight)
        ri2 = 2,   // 112  cents
        Ri1 = 3,   // 182  cents (Shuddh Re)
        Ri2 = 4,   // 204  cents
        ga1 = 5,   // 294  cents (Komal Ga)
        ga2 = 6,   // 316  cents
        Ga1 = 7,   // 386  cents (Shuddh Ga)
        Ga2 = 8,   // 408  cents
        Ma1 = 9,   // 498  cents (Shuddh Ma)
        Ma2 = 10,  // 520  cents
        ma1 = 11,  // 590  cents (Teevra Ma)
        ma2 = 12,  // 612  cents
        Pa = 13,   // 702  cents
        dha1 = 14, // 792  cents (Komal Dha)
        dha2 = 15, // 814  cents
        Dha1 = 16, // 884  cents (Shuddh Dha)
        Dha2 = 17, // 906  cents
        ni1 = 18,  // 996  cents (Komal Ni)
        ni2 = 19,  // 1018 cents
        Ni1 = 20,  // 1088 cents (Shuddh Ni)
        Ni2 = 21   // 1110 cents
    };

    struct SwaraWithShruti
    {
        Swara swara;
        Shruti shruti;
        float cents; // Distance from Sa in cents
    };

    // =========================================================================
    // SwaraMapper
    // =========================================================================

    class SwaraMapper
    {
    public:
        explicit SwaraMapper(PitchClass tonic = PitchClass::C);

        // ---- Tonic management -----------------------------------------------
        void setTonic(PitchClass tonic);
        [[nodiscard]] PitchClass getTonic() const { return tonic_; }

        /// Set the active raga for context-aware disambiguation.
        void setActiveRaga(const RagaDefinition *raga); // nullptr = no context

        // ---- Mapping --------------------------------------------------------

        /// Map a MIDI note → Swara (uses active raga context if available).
        [[nodiscard]] Swara fromMidiNote(uint8_t midiNote) const;

        /// Map a pitch class → Swara.
        [[nodiscard]] Swara fromPitchClass(PitchClass pc) const;

        /// Map pitch class + pitch-bend (cents) → the nearest Shruti.
        [[nodiscard]] SwaraWithShruti fromPitchClassWithBend(
            PitchClass pc, float pitchBendCents) const;

        /// Map a Swara → pitch class (relative to current tonic).
        [[nodiscard]] PitchClass toPitchClass(Swara swara) const;

        /// Map a Swara → MIDI note in a given octave.
        [[nodiscard]] uint8_t toMidiNote(Swara swara, int octave = 4) const;

        // ---- Sequence helpers -----------------------------------------------

        /// Convert a MIDI note sequence → swara sequence.
        [[nodiscard]] std::vector<Swara>
        toSwaraSequence(const std::vector<uint8_t> &midiNotes) const;

        /// Detect ascending (aroha) vs descending (avaroha) direction.
        enum class Direction
        {
            Ascending,
            Descending,
            Mixed,
            Static
        };
        [[nodiscard]] static Direction
        detectDirection(const std::vector<Swara> &seq);

        // ---- Names ----------------------------------------------------------
        [[nodiscard]] static std::string getSwaraName(Swara s);
        [[nodiscard]] static std::string getSwaraAbbrev(Swara s);
        [[nodiscard]] static std::string getShrutiName(Shruti sh);
        [[nodiscard]] static float getShrutiCents(Shruti sh);

    private:
        PitchClass tonic_ = PitchClass::C;
        const RagaDefinition *activeRaga_ = nullptr;

        // Default 12-tone → Swara (no context)
        static constexpr std::array<Swara, 12> kSemitoneToSwara = {
            Swara::Sa,  // 0
            Swara::ri,  // 1  komal re
            Swara::Ri,  // 2  shuddh re
            Swara::ga,  // 3  komal ga
            Swara::Ga,  // 4  shuddh ga
            Swara::Ma,  // 5  shuddh ma
            Swara::ma,  // 6  teevra ma
            Swara::Pa,  // 7
            Swara::dha, // 8  komal dha
            Swara::Dha, // 9  shuddh dha
            Swara::ni,  // 10 komal ni
            Swara::Ni   // 11 shuddh ni
        };

        // 22-shruti: cents from Sa
        static constexpr std::array<float, 22> kShrutiCents = {
            0.0f, 90.0f, 112.0f, 182.0f, 204.0f,
            294.0f, 316.0f, 386.0f, 408.0f, 498.0f,
            520.0f, 590.0f, 612.0f, 702.0f, 792.0f,
            814.0f, 884.0f, 906.0f, 996.0f, 1018.0f,
            1088.0f, 1110.0f};
    };

} // namespace samvad
