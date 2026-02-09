// ============================================================================
// SAMVAD — Chord Templates Database
// 200+ chord type definitions for template matching
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <string>

namespace samvad
{

    /// A chord template: defines which intervals (relative to root) form a chord type.
    struct ChordTemplate
    {
        ChordQuality quality;
        std::string name;
        PitchClassSet intervals; // Bit pattern relative to root (root = bit 0)

        /// Transpose this template to a specific root note.
        [[nodiscard]] PitchClassSet atRoot(PitchClass root) const
        {
            return intervals.transposed(static_cast<int>(root));
        }
    };

    /// Database of all chord templates.
    class ChordTemplateDatabase
    {
    public:
        ChordTemplateDatabase();

        /// Get all templates.
        [[nodiscard]] const std::vector<ChordTemplate> &getAll() const;

        /// Get templates for a specific quality.
        [[nodiscard]] std::vector<const ChordTemplate *> getByQuality(ChordQuality quality) const;

        /// Number of templates in the database.
        [[nodiscard]] size_t size() const;

    private:
        void buildTemplates();

        /// Helper: create a PitchClassSet from a list of semitone intervals.
        static PitchClassSet makeIntervalSet(const std::vector<int> &intervals);

        std::vector<ChordTemplate> templates_;
    };

} // namespace samvad
