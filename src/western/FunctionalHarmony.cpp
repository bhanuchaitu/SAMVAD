// ============================================================================
// SAMVAD — FunctionalHarmony.cpp
// Roman numeral analysis relative to a key center
// ============================================================================
#include "samvad/western/FunctionalHarmony.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace samvad
{

    // Major scale weights for Krumhansl-Schmuckler key-finding algorithm
    static constexpr std::array<float, 12> kMajorWeights = {
        6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
        2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f};

    // Minor scale weights
    static constexpr std::array<float, 12> kMinorWeights = {
        6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
        2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f};

    // Roman numeral names (uppercase = major, lowercase = minor)
    static const char *kMajorRomanNumerals[] = {
        "I", "bII", "II", "bIII", "III", "IV",
        "#IV", "V", "bVI", "VI", "bVII", "VII"};

    static const char *kMinorRomanNumerals[] = {
        "i", "bii", "ii", "biii", "iii", "iv",
        "#iv", "v", "bvi", "vi", "bvii", "vii"};

    FunctionalHarmony::FunctionalHarmony() = default;

    void FunctionalHarmony::setKey(PitchClass keyRoot, bool isMinor)
    {
        keyRoot_ = keyRoot;
        isMinor_ = isMinor;
    }

    std::string FunctionalHarmony::getRomanNumeral(const Chord &chord) const
    {
        int degree = getScaleDegree(chord.root);

        // Determine if the chord is "major" or "minor" quality
        bool isMinorChord = (chord.quality == ChordQuality::Minor ||
                             chord.quality == ChordQuality::Minor7 ||
                             chord.quality == ChordQuality::Minor9 ||
                             chord.quality == ChordQuality::Minor11 ||
                             chord.quality == ChordQuality::Minor13 ||
                             chord.quality == ChordQuality::MinorMajor7);

        bool isDiminished = (chord.quality == ChordQuality::Diminished ||
                             chord.quality == ChordQuality::Diminished7 ||
                             chord.quality == ChordQuality::HalfDiminished7);

        std::string numeral;
        if (isMinorChord)
        {
            numeral = kMinorRomanNumerals[degree];
        }
        else if (isDiminished)
        {
            numeral = kMinorRomanNumerals[degree];
            numeral += "°";
        }
        else
        {
            numeral = kMajorRomanNumerals[degree];
        }

        // Add quality suffix
        switch (chord.quality)
        {
        case ChordQuality::Dominant7:
            numeral += "7";
            break;
        case ChordQuality::Major7:
            numeral += "M7";
            break;
        case ChordQuality::Minor7:
            numeral += "7";
            break;
        case ChordQuality::Diminished7:
            numeral += "7";
            break;
        case ChordQuality::HalfDiminished7:
            numeral += "ø7";
            break;
        case ChordQuality::Dominant9:
            numeral += "9";
            break;
        case ChordQuality::Dominant11:
            numeral += "11";
            break;
        case ChordQuality::Dominant13:
            numeral += "13";
            break;
        default:
            break;
        }

        return numeral;
    }

    PitchClass FunctionalHarmony::detectKey(const std::vector<Chord> &chords,
                                            bool *outIsMinor) const
    {
        if (chords.empty())
        {
            if (outIsMinor)
                *outIsMinor = false;
            return PitchClass::C;
        }

        // Build a pitch class distribution from the chord roots
        std::array<float, 12> rootDist{};
        for (const auto &chord : chords)
        {
            float weight = static_cast<float>(chord.confidence * chord.duration);
            rootDist[static_cast<int>(chord.root)] += weight;
        }

        // Normalize
        float sum = 0.0f;
        for (float v : rootDist)
            sum += v;
        if (sum > 0.0f)
        {
            for (float &v : rootDist)
                v /= sum;
        }

        // Correlate with each possible key (major and minor)
        float bestCorrelation = -1.0f;
        PitchClass bestKey = PitchClass::C;
        bool bestIsMinor = false;

        for (int key = 0; key < NUM_PITCH_CLASSES; ++key)
        {
            // Major key correlation
            float majorCorr = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                majorCorr += rootDist[i] * kMajorWeights[(i - key + 12) % 12];
            }
            if (majorCorr > bestCorrelation)
            {
                bestCorrelation = majorCorr;
                bestKey = static_cast<PitchClass>(key);
                bestIsMinor = false;
            }

            // Minor key correlation
            float minorCorr = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                minorCorr += rootDist[i] * kMinorWeights[(i - key + 12) % 12];
            }
            if (minorCorr > bestCorrelation)
            {
                bestCorrelation = minorCorr;
                bestKey = static_cast<PitchClass>(key);
                bestIsMinor = true;
            }
        }

        if (outIsMinor)
            *outIsMinor = bestIsMinor;
        return bestKey;
    }

    PitchClass FunctionalHarmony::getKeyRoot() const
    {
        return keyRoot_;
    }

    bool FunctionalHarmony::isMinorKey() const
    {
        return isMinor_;
    }

    int FunctionalHarmony::getScaleDegree(PitchClass chordRoot) const
    {
        int root = static_cast<int>(chordRoot);
        int key = static_cast<int>(keyRoot_);
        return ((root - key) % 12 + 12) % 12;
    }

} // namespace samvad
