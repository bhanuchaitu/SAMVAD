// ============================================================================
// SAMVAD — Raga Database (Phase 2)
// In-memory raga definitions with JSON loading support
// 20 Hindustani + 10 Carnatic ragas
// ============================================================================
#pragma once

#include "samvad/common/MusicTypes.h"
#include <vector>
#include <string>
#include <optional>
#include <unordered_map>
#include <functional>

namespace samvad
{

    // ========================================================================
    // Extended supporting types
    // ========================================================================

    struct PakadPhrase
    {
        std::vector<Swara> swaras;
        float importance = 0.5f; // 0–1: diagnostic weight
        float frequency = 0.5f;  // 0–1: expected occurrence rate
    };

    struct GamakaPattern
    {
        Swara swara;
        GamakaType type = GamakaType::None;
        float deviationCents = 0.0f;
        float speed = 0.5f; // 0=slow … 1=fast
    };

    // ========================================================================
    // RagaDefinition
    // ========================================================================

    struct RagaDefinition
    {
        std::string ragaId;    // Unique snake_case key
        std::string name;      // Display name
        std::string tradition; // "hindustani" | "carnatic"
        int melakarataId = 0;  // Carnatic melakarta (0 if N/A)
        std::string thaat;     // Parent thaat / melakarta name

        std::vector<Swara> aroha;        // Ascending scale
        std::vector<Swara> avaroha;      // Descending scale
        std::vector<Swara> varjitSwaras; // Forbidden notes

        Swara vadi = Swara::Sa;
        Swara samvadi = Swara::Pa;

        std::vector<PakadPhrase> pakadPhrases;
        std::vector<GamakaPattern> gamakaPatterns;

        // Metadata
        std::string timeOfDay; // "morning", "evening", …
        std::string rasa;      // mood/sentiment
        std::string jati;      // sampurna / shadava / audava
        std::vector<std::string> similarRagas;

        // --- helpers ---
        [[nodiscard]] bool hasSwara(Swara s) const;
        [[nodiscard]] bool isForbidden(Swara s) const;
        [[nodiscard]] bool isAudava() const;   // 5-note
        [[nodiscard]] bool isShadava() const;  // 6-note
        [[nodiscard]] bool isSampurna() const; // 7-note
    };

    // ========================================================================
    // RagaDatabase
    // ========================================================================

    class RagaDatabase
    {
    public:
        RagaDatabase();
        ~RagaDatabase();

        RagaDatabase(const RagaDatabase &) = delete;
        RagaDatabase &operator=(const RagaDatabase &) = delete;

        // ---- Loading -------------------------------------------------------

        /// Load all built-in ragas (20 Hindustani + 10 Carnatic).
        void loadBuiltinRagas();

        /// Load additional ragas from a JSON file.
        /// Returns false if the file cannot be parsed.
        bool loadFromJsonFile(const std::string &path);

        /// Add a single definition programmatically.
        void addRaga(const RagaDefinition &def);

        // ---- Queries -------------------------------------------------------

        [[nodiscard]] const std::vector<RagaDefinition> &getAll() const;

        [[nodiscard]] std::optional<const RagaDefinition *>
        findByName(const std::string &name) const;

        [[nodiscard]] std::optional<const RagaDefinition *>
        findById(const std::string &id) const;

        [[nodiscard]] std::vector<const RagaDefinition *>
        findByThaat(const std::string &thaat) const;

        [[nodiscard]] std::vector<const RagaDefinition *>
        findByTradition(const std::string &tradition) const;

        /// Ragas whose aroha contains all of the given swaras.
        [[nodiscard]] std::vector<const RagaDefinition *>
        findBySwaras(const std::vector<Swara> &swaras) const;

        /// Ragas compatible with a played swara set (no forbidden notes triggered).
        [[nodiscard]] std::vector<const RagaDefinition *>
        findCompatible(const std::vector<Swara> &playedSwaras) const;

        [[nodiscard]] size_t size() const { return ragas_.size(); }

        using ForEachCb = std::function<void(const RagaDefinition &)>;
        void forEach(ForEachCb cb) const;

    private:
        void buildIndex();
        void loadHindustaniRagas();
        void loadCarnaticRagas();

        std::vector<RagaDefinition> ragas_;
        std::unordered_map<std::string, size_t> nameIndex_; // name  → index
        std::unordered_map<std::string, size_t> idIndex_;   // ragaId → index
    };

} // namespace samvad
