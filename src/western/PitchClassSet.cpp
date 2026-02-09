// ============================================================================
// SAMVAD — PitchClassSet.cpp
// Utility functions for pitch class set analysis
// ============================================================================
#include "samvad/western/PitchClassSet.h"
#include <algorithm>

namespace samvad
{
    namespace pcs
    {

        PitchClassSet fromMidiNotes(const std::vector<uint8_t> &notes)
        {
            PitchClassSet result;
            for (auto note : notes)
            {
                result.set(static_cast<PitchClass>(note % NUM_PITCH_CLASSES));
            }
            return result;
        }

        std::vector<PitchClass> toVector(const PitchClassSet &pcs)
        {
            std::vector<PitchClass> result;
            for (int i = 0; i < NUM_PITCH_CLASSES; ++i)
            {
                auto pc = static_cast<PitchClass>(i);
                if (pcs.has(pc))
                {
                    result.push_back(pc);
                }
            }
            return result;
        }

        std::vector<int> intervalVector(const PitchClassSet &pcs)
        {
            std::vector<int> notes;
            for (int i = 0; i < NUM_PITCH_CLASSES; ++i)
            {
                if (pcs.has(static_cast<PitchClass>(i)))
                {
                    notes.push_back(i);
                }
            }

            std::vector<int> intervals;
            if (notes.size() < 2)
                return intervals;

            for (size_t i = 1; i < notes.size(); ++i)
            {
                intervals.push_back(notes[i] - notes[i - 1]);
            }
            // Wrap-around interval
            intervals.push_back(12 - notes.back() + notes.front());
            return intervals;
        }

        PitchClassSet normalForm(const PitchClassSet &pcs)
        {
            if (pcs.count() == 0)
                return pcs;

            auto notes = toVector(pcs);
            std::vector<int> noteInts;
            for (auto pc : notes)
                noteInts.push_back(static_cast<int>(pc));

            int n = static_cast<int>(noteInts.size());
            int bestRotation = 0;
            int bestSpan = 12;

            // Try each rotation, find the one with smallest span
            for (int r = 0; r < n; ++r)
            {
                int span = ((noteInts[(r + n - 1) % n] - noteInts[r]) % 12 + 12) % 12;
                if (span < bestSpan)
                {
                    bestSpan = span;
                    bestRotation = r;
                }
            }

            // Build the normal form set transposed so first note is 0
            int offset = noteInts[bestRotation];
            PitchClassSet result;
            for (int i = 0; i < n; ++i)
            {
                int idx = (bestRotation + i) % n;
                int transposed = ((noteInts[idx] - offset) % 12 + 12) % 12;
                result.set(static_cast<PitchClass>(transposed));
            }
            return result;
        }

        PitchClassSet primeForm(const PitchClassSet &pcs)
        {
            // Compute normal form and its inversion's normal form, pick the more compact
            PitchClassSet nf = normalForm(pcs);

            // Invert: replace each pitch class i with (12 - i) % 12
            PitchClassSet inverted;
            for (int i = 0; i < NUM_PITCH_CLASSES; ++i)
            {
                if (pcs.has(static_cast<PitchClass>(i)))
                {
                    inverted.set(static_cast<PitchClass>((12 - i) % 12));
                }
            }
            PitchClassSet invertedNF = normalForm(inverted);

            // Compare: pick the one with smaller interval content
            auto iv1 = intervalVector(nf);
            auto iv2 = intervalVector(invertedNF);

            // Lexicographic comparison
            if (iv1 <= iv2)
                return nf;
            return invertedNF;
        }

        PitchClassSet complement(const PitchClassSet &pcs)
        {
            PitchClassSet result;
            result.bits = (~pcs.bits) & 0x0FFF;
            return result;
        }

        bool isSubset(const PitchClassSet &a, const PitchClassSet &b)
        {
            return (a.bits & b.bits) == a.bits;
        }

        float jaccardSimilarity(const PitchClassSet &a, const PitchClassSet &b)
        {
            PitchClassSet intersection;
            intersection.bits = a.bits & b.bits;

            PitchClassSet unionSet;
            unionSet.bits = a.bits | b.bits;

            int unionCount = unionSet.count();
            if (unionCount == 0)
                return 0.0f;

            return static_cast<float>(intersection.count()) / static_cast<float>(unionCount);
        }

    } // namespace pcs
} // namespace samvad
