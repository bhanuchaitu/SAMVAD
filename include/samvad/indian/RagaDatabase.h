// ============================================================================
// SAMVAD — Raga Database
// Contains raga definitions: aroha, avaroha, characteristic phrases, vadi/samvadi
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <string>
#include <optional>
#include <unordered_map>

namespace samvad
{

    /// A raga definition.
    struct RagaDefinition
    {
        std::string name;
        std::string thaat;          // Parent thaat/melakartha
        std::vector<Swara> aroha;   // Ascending scale
        std::vector<Swara> avaroha; // Descending scale
        Swara vadi = Swara::Sa;     // Most important note
        Swara samvadi = Swara::Pa;  // Second most important
        std::vector<std::vector<Swara>> characteristicPhrases;
        std::vector<Swara> varjitSwaras; // Omitted notes
        std::string timeOfDay;           // Prahar (time association)
        std::string mood;                // Rasa/mood
    };

    /// Database of raga definitions.
    class RagaDatabase
    {
    public:
        RagaDatabase();
        ~RagaDatabase();

        /// Initialize with built-in raga definitions.
        void loadBuiltinRagas();

        /// Get all raga definitions.
        [[nodiscard]] const std::vector<RagaDefinition> &getAll() const;

        /// Find a raga by name.
        [[nodiscard]] std::optional<const RagaDefinition *> findByName(
            const std::string &name) const;

        /// Find ragas that use a specific set of swaras.
        [[nodiscard]] std::vector<const RagaDefinition *> findBySwaras(
            const std::vector<Swara> &swaras) const;

        /// Get ragas in a specific thaat.
        [[nodiscard]] std::vector<const RagaDefinition *> findByThaat(
            const std::string &thaat) const;

        /// Number of ragas in the database.
        [[nodiscard]] size_t size() const;

    private:
        std::vector<RagaDefinition> ragas_;
        std::unordered_map<std::string, size_t> nameIndex_;
    };

} // namespace samvad
