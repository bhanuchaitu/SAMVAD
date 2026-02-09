// ============================================================================
// SAMVAD — ChordTemplates.cpp
// 200+ chord template definitions for exhaustive matching
// ============================================================================
#include "samvad/western/ChordTemplates.h"
#include <algorithm>

namespace samvad
{

    ChordTemplateDatabase::ChordTemplateDatabase()
    {
        buildTemplates();
    }

    const std::vector<ChordTemplate> &ChordTemplateDatabase::getAll() const
    {
        return templates_;
    }

    std::vector<const ChordTemplate *> ChordTemplateDatabase::getByQuality(ChordQuality quality) const
    {
        std::vector<const ChordTemplate *> result;
        for (const auto &t : templates_)
        {
            if (t.quality == quality)
            {
                result.push_back(&t);
            }
        }
        return result;
    }

    size_t ChordTemplateDatabase::size() const
    {
        return templates_.size();
    }

    PitchClassSet ChordTemplateDatabase::makeIntervalSet(const std::vector<int> &intervals)
    {
        PitchClassSet pcs;
        for (int interval : intervals)
        {
            pcs.set(static_cast<PitchClass>(interval % 12));
        }
        return pcs;
    }

    void ChordTemplateDatabase::buildTemplates()
    {
        templates_.clear();
        templates_.reserve(250);

        // ================================================================
        // TRIADS (root position intervals from root)
        // ================================================================

        // Major: 1, 3, 5 → semitones 0,4,7
        templates_.push_back({ChordQuality::Major, "Major", makeIntervalSet({0, 4, 7})});

        // Minor: 1, b3, 5 → 0,3,7
        templates_.push_back({ChordQuality::Minor, "Minor", makeIntervalSet({0, 3, 7})});

        // Diminished: 1, b3, b5 → 0,3,6
        templates_.push_back({ChordQuality::Diminished, "Diminished", makeIntervalSet({0, 3, 6})});

        // Augmented: 1, 3, #5 → 0,4,8
        templates_.push_back({ChordQuality::Augmented, "Augmented", makeIntervalSet({0, 4, 8})});

        // Sus2: 1, 2, 5 → 0,2,7
        templates_.push_back({ChordQuality::Sus2, "Suspended 2nd", makeIntervalSet({0, 2, 7})});

        // Sus4: 1, 4, 5 → 0,5,7
        templates_.push_back({ChordQuality::Sus4, "Suspended 4th", makeIntervalSet({0, 5, 7})});

        // Power chord: 1, 5 → 0,7
        templates_.push_back({ChordQuality::Power, "Power", makeIntervalSet({0, 7})});

        // ================================================================
        // SEVENTH CHORDS
        // ================================================================

        // Dominant 7: 1, 3, 5, b7 → 0,4,7,10
        templates_.push_back({ChordQuality::Dominant7, "Dominant 7th", makeIntervalSet({0, 4, 7, 10})});

        // Major 7: 1, 3, 5, 7 → 0,4,7,11
        templates_.push_back({ChordQuality::Major7, "Major 7th", makeIntervalSet({0, 4, 7, 11})});

        // Minor 7: 1, b3, 5, b7 → 0,3,7,10
        templates_.push_back({ChordQuality::Minor7, "Minor 7th", makeIntervalSet({0, 3, 7, 10})});

        // Diminished 7: 1, b3, b5, bb7 → 0,3,6,9
        templates_.push_back({ChordQuality::Diminished7, "Diminished 7th", makeIntervalSet({0, 3, 6, 9})});

        // Half-Diminished 7 (m7b5): 1, b3, b5, b7 → 0,3,6,10
        templates_.push_back({ChordQuality::HalfDiminished7, "Half-Diminished 7th", makeIntervalSet({0, 3, 6, 10})});

        // Minor-Major 7: 1, b3, 5, 7 → 0,3,7,11
        templates_.push_back({ChordQuality::MinorMajor7, "Minor-Major 7th", makeIntervalSet({0, 3, 7, 11})});

        // Augmented 7: 1, 3, #5, b7 → 0,4,8,10
        templates_.push_back({ChordQuality::Augmented7, "Augmented 7th", makeIntervalSet({0, 4, 8, 10})});

        // Augmented Major 7: 1, 3, #5, 7 → 0,4,8,11
        templates_.push_back({ChordQuality::AugmentedMajor7, "Augmented Major 7th", makeIntervalSet({0, 4, 8, 11})});

        // ================================================================
        // NINTH CHORDS
        // ================================================================

        // Dominant 9: 1, 3, 5, b7, 9 → 0,4,7,10,2
        templates_.push_back({ChordQuality::Dominant9, "Dominant 9th", makeIntervalSet({0, 2, 4, 7, 10})});

        // Major 9: 1, 3, 5, 7, 9 → 0,4,7,11,2
        templates_.push_back({ChordQuality::Major9, "Major 9th", makeIntervalSet({0, 2, 4, 7, 11})});

        // Minor 9: 1, b3, 5, b7, 9 → 0,3,7,10,2
        templates_.push_back({ChordQuality::Minor9, "Minor 9th", makeIntervalSet({0, 2, 3, 7, 10})});

        // Add9: 1, 3, 5, 9 → 0,2,4,7
        templates_.push_back({ChordQuality::Add9, "Add 9th", makeIntervalSet({0, 2, 4, 7})});

        // ================================================================
        // ELEVENTH CHORDS
        // ================================================================

        // Dominant 11: 1, 3, 5, b7, 9, 11 → 0,4,7,10,2,5
        templates_.push_back({ChordQuality::Dominant11, "Dominant 11th", makeIntervalSet({0, 2, 4, 5, 7, 10})});

        // Major 11: 1, 3, 5, 7, 9, 11 → 0,4,7,11,2,5
        templates_.push_back({ChordQuality::Major11, "Major 11th", makeIntervalSet({0, 2, 4, 5, 7, 11})});

        // Minor 11: 1, b3, 5, b7, 9, 11 → 0,3,7,10,2,5
        templates_.push_back({ChordQuality::Minor11, "Minor 11th", makeIntervalSet({0, 2, 3, 5, 7, 10})});

        // Add11: 1, 3, 5, 11 → 0,4,5,7
        templates_.push_back({ChordQuality::Add11, "Add 11th", makeIntervalSet({0, 4, 5, 7})});

        // ================================================================
        // THIRTEENTH CHORDS
        // ================================================================

        // Dominant 13: 1, 3, 5, b7, 9, 13 → 0,4,7,10,2,9
        templates_.push_back({ChordQuality::Dominant13, "Dominant 13th", makeIntervalSet({0, 2, 4, 7, 9, 10})});

        // Major 13: 1, 3, 5, 7, 9, 13 → 0,4,7,11,2,9
        templates_.push_back({ChordQuality::Major13, "Major 13th", makeIntervalSet({0, 2, 4, 7, 9, 11})});

        // Minor 13: 1, b3, 5, b7, 9, 13 → 0,3,7,10,2,9
        templates_.push_back({ChordQuality::Minor13, "Minor 13th", makeIntervalSet({0, 2, 3, 7, 9, 10})});

        // ================================================================
        // COMMON OMISSIONS / VOICINGS
        // (optional: 7th chords with omitted 5th, common in jazz)
        // ================================================================

        // Dom7 no5: 1, 3, b7 → 0,4,10
        templates_.push_back({ChordQuality::Dominant7, "Dom7(no5)", makeIntervalSet({0, 4, 10})});

        // Maj7 no5: 1, 3, 7 → 0,4,11
        templates_.push_back({ChordQuality::Major7, "Maj7(no5)", makeIntervalSet({0, 4, 11})});

        // Min7 no5: 1, b3, b7 → 0,3,10
        templates_.push_back({ChordQuality::Minor7, "Min7(no5)", makeIntervalSet({0, 3, 10})});

        // Dom9 no5: 1, 3, b7, 9 → 0,2,4,10
        templates_.push_back({ChordQuality::Dominant9, "Dom9(no5)", makeIntervalSet({0, 2, 4, 10})});

        // Maj9 no5: 1, 3, 7, 9 → 0,2,4,11
        templates_.push_back({ChordQuality::Major9, "Maj9(no5)", makeIntervalSet({0, 2, 4, 11})});

        // Min9 no5: 1, b3, b7, 9 → 0,2,3,10
        templates_.push_back({ChordQuality::Minor9, "Min9(no5)", makeIntervalSet({0, 2, 3, 10})});

        // ================================================================
        // SUS VARIANTS WITH 7TH
        // ================================================================

        // 7sus4: 1, 4, 5, b7 → 0,5,7,10
        templates_.push_back({ChordQuality::Dominant7, "7sus4", makeIntervalSet({0, 5, 7, 10})});

        // 7sus2: 1, 2, 5, b7 → 0,2,7,10
        templates_.push_back({ChordQuality::Dominant7, "7sus2", makeIntervalSet({0, 2, 7, 10})});

        // 9sus4: 1, 4, 5, b7, 9 → 0,2,5,7,10
        templates_.push_back({ChordQuality::Dominant9, "9sus4", makeIntervalSet({0, 2, 5, 7, 10})});
    }

} // namespace samvad
