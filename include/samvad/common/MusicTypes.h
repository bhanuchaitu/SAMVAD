// ============================================================================
// SAMVAD — Core Music Types
// Common data structures used across the entire system
// ============================================================================
#pragma once

#include <string>
#include <vector>
#include <array>
#include <cstdint>
#include <atomic>
#include <chrono>

namespace samvad
{

    // ============================================================================
    // Fundamental Constants
    // ============================================================================
    constexpr int NUM_PITCH_CLASSES = 12;
    constexpr int MIDI_NOTE_COUNT = 128;
    constexpr int MIDDLE_C = 60; // MIDI note number for C4
    constexpr double DEFAULT_A4_FREQ = 440.0;
    constexpr int SHRUTI_COUNT = 22;

    // ============================================================================
    // Note Names
    // ============================================================================
    enum class PitchClass : uint8_t
    {
        C = 0,
        Cs = 1,
        D = 2,
        Ds = 3,
        E = 4,
        F = 5,
        Fs = 6,
        G = 7,
        Gs = 8,
        A = 9,
        As = 10,
        B = 11
    };

    inline const char *pitchClassName(PitchClass pc)
    {
        static const char *names[] = {
            "C", "C#", "D", "D#", "E", "F",
            "F#", "G", "G#", "A", "A#", "B"};
        return names[static_cast<int>(pc)];
    }

    inline const char *pitchClassNameFlat(PitchClass pc)
    {
        static const char *names[] = {
            "C", "Db", "D", "Eb", "E", "F",
            "Gb", "G", "Ab", "A", "Bb", "B"};
        return names[static_cast<int>(pc)];
    }

    // ============================================================================
    // Chord Quality
    // ============================================================================
    enum class ChordQuality
    {
        Major,
        Minor,
        Diminished,
        Augmented,
        Sus2,
        Sus4,
        Dominant7,
        Major7,
        Minor7,
        Diminished7,
        HalfDiminished7,
        MinorMajor7,
        Augmented7,
        AugmentedMajor7,
        Dominant9,
        Major9,
        Minor9,
        Dominant11,
        Major11,
        Minor11,
        Dominant13,
        Major13,
        Minor13,
        Power, // 5th only
        Add9,
        Add11,
        Unknown
    };

    inline const char *chordQualityName(ChordQuality q)
    {
        switch (q)
        {
        case ChordQuality::Major:
            return "maj";
        case ChordQuality::Minor:
            return "min";
        case ChordQuality::Diminished:
            return "dim";
        case ChordQuality::Augmented:
            return "aug";
        case ChordQuality::Sus2:
            return "sus2";
        case ChordQuality::Sus4:
            return "sus4";
        case ChordQuality::Dominant7:
            return "7";
        case ChordQuality::Major7:
            return "maj7";
        case ChordQuality::Minor7:
            return "min7";
        case ChordQuality::Diminished7:
            return "dim7";
        case ChordQuality::HalfDiminished7:
            return "m7b5";
        case ChordQuality::MinorMajor7:
            return "mMaj7";
        case ChordQuality::Augmented7:
            return "aug7";
        case ChordQuality::AugmentedMajor7:
            return "augMaj7";
        case ChordQuality::Dominant9:
            return "9";
        case ChordQuality::Major9:
            return "maj9";
        case ChordQuality::Minor9:
            return "min9";
        case ChordQuality::Dominant11:
            return "11";
        case ChordQuality::Major11:
            return "maj11";
        case ChordQuality::Minor11:
            return "min11";
        case ChordQuality::Dominant13:
            return "13";
        case ChordQuality::Major13:
            return "maj13";
        case ChordQuality::Minor13:
            return "min13";
        case ChordQuality::Power:
            return "5";
        case ChordQuality::Add9:
            return "add9";
        case ChordQuality::Add11:
            return "add11";
        case ChordQuality::Unknown:
            return "?";
        }
        return "?";
    }

    // ============================================================================
    // Chord Representation
    // ============================================================================
    struct Chord
    {
        PitchClass root = PitchClass::C;
        ChordQuality quality = ChordQuality::Unknown;
        std::vector<int> extensions;          // e.g., {9, 11, 13}
        std::vector<std::string> alterations; // e.g., {"b9", "#11"}
        int inversion = 0;                    // 0=root, 1=1st, 2=2nd, 3=3rd
        PitchClass bassNote = PitchClass::C;  // For slash chords
        float confidence = 0.0f;              // 0.0 to 1.0
        double timestamp = 0.0;               // Position in seconds
        double duration = 0.0;                // Duration in seconds
        std::string functionalRole;           // "I", "V7", "ii", etc.

        [[nodiscard]] std::string name() const
        {
            std::string result = pitchClassName(root);
            result += chordQualityName(quality);
            for (const auto &alt : alterations)
            {
                result += "(" + alt + ")";
            }
            if (inversion > 0)
            {
                result += "/" + std::string(pitchClassName(bassNote));
            }
            return result;
        }

        [[nodiscard]] bool isValid() const
        {
            return quality != ChordQuality::Unknown && confidence > 0.0f;
        }
    };

    // ============================================================================
    // MIDI Note Event
    // ============================================================================
    struct NoteEvent
    {
        uint8_t note = 0;     // MIDI note number (0-127)
        uint8_t velocity = 0; // 0-127
        bool isNoteOn = false;
        double timestamp = 0.0; // High-resolution timestamp (seconds)
        uint8_t channel = 0;    // MIDI channel (0-15)

        [[nodiscard]] PitchClass pitchClass() const
        {
            return static_cast<PitchClass>(note % NUM_PITCH_CLASSES);
        }

        [[nodiscard]] int octave() const
        {
            return (note / NUM_PITCH_CLASSES) - 1; // MIDI octave convention
        }

        [[nodiscard]] bool isBelowMiddleC() const
        {
            return note < MIDDLE_C;
        }
    };

    // ============================================================================
    // Pitch Class Set — bitfield representation for fast chord matching
    // ============================================================================
    struct PitchClassSet
    {
        uint16_t bits = 0; // 12-bit bitfield, bit 0 = C, bit 11 = B

        void set(PitchClass pc) { bits |= (1u << static_cast<int>(pc)); }
        void clear(PitchClass pc) { bits &= ~(1u << static_cast<int>(pc)); }
        void clearAll() { bits = 0; }
        [[nodiscard]] bool has(PitchClass pc) const { return (bits >> static_cast<int>(pc)) & 1u; }
        [[nodiscard]] int count() const
        {
            // Count set bits
            uint16_t v = bits & 0x0FFF;
            int c = 0;
            while (v)
            {
                c += v & 1;
                v >>= 1;
            }
            return c;
        }

        // Transpose up by semitones (rotate left)
        [[nodiscard]] PitchClassSet transposed(int semitones) const
        {
            semitones = ((semitones % 12) + 12) % 12;
            uint16_t masked = bits & 0x0FFF;
            uint16_t result = ((masked << semitones) | (masked >> (12 - semitones))) & 0x0FFF;
            return {result};
        }

        bool operator==(const PitchClassSet &other) const { return bits == other.bits; }
        bool operator!=(const PitchClassSet &other) const { return bits != other.bits; }
    };

    // ============================================================================
    // Indian Classical — Swara Names
    // ============================================================================
    enum class Swara : uint8_t
    {
        Sa = 0,
        ri = 1,
        Ri = 2,
        ga = 3,
        Ga = 4,
        Ma = 5,
        ma = 6,
        Pa = 7,
        dha = 8,
        Dha = 9,
        ni = 10,
        Ni = 11
    };

    inline const char *swaraName(Swara s)
    {
        static const char *names[] = {
            "S", "r", "R", "g", "G", "m", "M", "P",
            "d", "D", "n", "N"};
        return names[static_cast<int>(s)];
    }

    // ============================================================================
    // Gamaka Types
    // ============================================================================
    enum class GamakaType
    {
        None,
        Kampita, // Oscillation
        Nokku,   // Stressed touch
        Jaru,    // Slide
        Meend,   // Glide
        Kan,     // Grace note
        Andolan  // Slow oscillation
    };

    inline const char *gamakaTypeName(GamakaType g)
    {
        switch (g)
        {
        case GamakaType::None:
            return "none";
        case GamakaType::Kampita:
            return "kampita";
        case GamakaType::Nokku:
            return "nokku";
        case GamakaType::Jaru:
            return "jaru";
        case GamakaType::Meend:
            return "meend";
        case GamakaType::Kan:
            return "kan";
        case GamakaType::Andolan:
            return "andolan";
        }
        return "unknown";
    }

    // ============================================================================
    // Raga Detection Result
    // ============================================================================
    struct RagaCandidate
    {
        std::string ragaId;
        std::string ragaName;  // Display name (Phase 2)
        std::string tradition; // "hindustani" or "carnatic"
        std::string thaat;     // Parent thaat (Phase 2)
        float confidence = 0.0f;
        bool hasForbiddenNotes = false;
        std::vector<std::string> matchedPhrases;
    };

    struct RagaDetectionResult
    {
        std::vector<RagaCandidate> candidates; // Top candidates (max 3)
        std::vector<uint8_t> forbiddenNotes;
        double timestamp = 0.0;
    };

    // ============================================================================
    // Detection Result (combined output)
    // ============================================================================
    struct DetectionResult
    {
        Chord chord;
        RagaDetectionResult raga;
        double latencyMs = 0.0; // Processing latency
        uint64_t frameId = 0;   // Monotonic frame counter

        using Clock = std::chrono::high_resolution_clock;
        Clock::time_point createdAt = Clock::now();
    };

    // ============================================================================
    // Active Note State — Thread-safe snapshot of currently held notes
    // ============================================================================
    struct ActiveNoteState
    {
        std::array<uint8_t, MIDI_NOTE_COUNT> velocities{}; // 0 = off, >0 = on
        int activeCount = 0;
        double lastEventTime = 0.0;

        void noteOn(uint8_t note, uint8_t velocity)
        {
            if (note < MIDI_NOTE_COUNT)
            {
                if (velocities[note] == 0)
                    activeCount++;
                velocities[note] = velocity;
            }
        }

        void noteOff(uint8_t note)
        {
            if (note < MIDI_NOTE_COUNT && velocities[note] > 0)
            {
                velocities[note] = 0;
                activeCount--;
            }
        }

        void clear()
        {
            velocities.fill(0);
            activeCount = 0;
        }

        [[nodiscard]] PitchClassSet toPitchClassSet() const
        {
            PitchClassSet pcs;
            for (int i = 0; i < MIDI_NOTE_COUNT; ++i)
            {
                if (velocities[i] > 0)
                {
                    pcs.set(static_cast<PitchClass>(i % NUM_PITCH_CLASSES));
                }
            }
            return pcs;
        }

        // Get notes below/above split point for hand separation
        [[nodiscard]] PitchClassSet leftHandPCS(uint8_t splitPoint = MIDDLE_C) const
        {
            PitchClassSet pcs;
            for (int i = 0; i < splitPoint && i < MIDI_NOTE_COUNT; ++i)
            {
                if (velocities[i] > 0)
                {
                    pcs.set(static_cast<PitchClass>(i % NUM_PITCH_CLASSES));
                }
            }
            return pcs;
        }

        [[nodiscard]] PitchClassSet rightHandPCS(uint8_t splitPoint = MIDDLE_C) const
        {
            PitchClassSet pcs;
            for (int i = splitPoint; i < MIDI_NOTE_COUNT; ++i)
            {
                if (velocities[i] > 0)
                {
                    pcs.set(static_cast<PitchClass>(i % NUM_PITCH_CLASSES));
                }
            }
            return pcs;
        }

        [[nodiscard]] uint8_t lowestNote() const
        {
            for (int i = 0; i < MIDI_NOTE_COUNT; ++i)
            {
                if (velocities[i] > 0)
                    return static_cast<uint8_t>(i);
            }
            return 0;
        }

        [[nodiscard]] uint8_t highestNote() const
        {
            for (int i = MIDI_NOTE_COUNT - 1; i >= 0; --i)
            {
                if (velocities[i] > 0)
                    return static_cast<uint8_t>(i);
            }
            return 0;
        }
    };

} // namespace samvad
