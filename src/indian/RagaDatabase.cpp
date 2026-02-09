// ============================================================================
// SAMVAD — RagaDatabase.cpp
// Built-in raga definitions: aroha, avaroha, characteristic phrases
// ============================================================================
#include "samvad/indian/RagaDatabase.h"
#include <algorithm>

namespace samvad
{

    RagaDatabase::RagaDatabase() = default;
    RagaDatabase::~RagaDatabase() = default;

    void RagaDatabase::loadBuiltinRagas()
    {
        ragas_.clear();
        nameIndex_.clear();

        using S = Swara;

        // ================================================================
        // THAAT-BASED RAGAS (Hindustani system — 10 thaats)
        // ================================================================

        // --- BILAWAL THAAT (Natural major) ---
        {
            RagaDefinition r;
            r.name = "Bilawal";
            r.thaat = "Bilawal";
            r.aroha = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Dha;
            r.samvadi = S::Ga;
            r.characteristicPhrases = {{S::Ga, S::Ri, S::Sa}, {S::Pa, S::Dha, S::Ni}};
            r.timeOfDay = "Late morning";
            r.mood = "Devotional, peaceful";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Alhaiya Bilawal";
            r.thaat = "Bilawal";
            r.aroha = {S::Sa, S::Ri, S::Ga, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Dha;
            r.samvadi = S::Ga;
            r.varjitSwaras = {S::Ma}; // Ma omitted in aroha
            r.characteristicPhrases = {{S::Ga, S::Pa, S::Dha}, {S::Ni, S::Dha, S::Pa}};
            r.timeOfDay = "Late morning";
            r.mood = "Grand, majestic";
            ragas_.push_back(r);
        }

        // --- KHAMAJ THAAT ---
        {
            RagaDefinition r;
            r.name = "Khamaj";
            r.thaat = "Khamaj";
            r.aroha = {S::Sa, S::Ga, S::Ma, S::Pa, S::Dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::ni;
            r.characteristicPhrases = {{S::Sa, S::Ga, S::Ma, S::Pa}, {S::ni, S::Dha, S::Pa}};
            r.timeOfDay = "Late evening";
            r.mood = "Romantic, light";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Des";
            r.thaat = "Khamaj";
            r.aroha = {S::Sa, S::Ri, S::Ma, S::Pa, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ri;
            r.samvadi = S::Pa;
            r.varjitSwaras = {S::Ga}; // Ga omitted in aroha
            r.characteristicPhrases = {{S::Ri, S::Ma, S::Pa}, {S::ni, S::Dha, S::Pa}};
            r.timeOfDay = "Late night";
            r.mood = "Romantic";
            ragas_.push_back(r);
        }

        // --- KAFI THAAT ---
        {
            RagaDefinition r;
            r.name = "Kafi";
            r.thaat = "Kafi";
            r.aroha = {S::Sa, S::Ri, S::ga, S::Ma, S::Pa, S::Dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::Dha, S::Pa, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi = S::Pa;
            r.samvadi = S::Sa;
            r.characteristicPhrases = {{S::ga, S::Ma, S::Pa}, {S::Pa, S::Ma, S::ga, S::Ri}};
            r.timeOfDay = "Late night";
            r.mood = "Romantic, rainy season";
            ragas_.push_back(r);
        }

        // --- ASAVARI THAAT ---
        {
            RagaDefinition r;
            r.name = "Asavari";
            r.thaat = "Asavari";
            r.aroha = {S::Sa, S::Ri, S::Ma, S::Pa, S::dha, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi = S::dha;
            r.samvadi = S::ga;
            r.varjitSwaras = {S::Ga, S::Ni};
            r.characteristicPhrases = {{S::dha, S::Pa, S::Ma, S::ga}, {S::Ma, S::Pa, S::dha}};
            r.timeOfDay = "Late morning";
            r.mood = "Pathos, sorrow";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Darbari Kanada";
            r.thaat = "Asavari";
            r.aroha = {S::Sa, S::Ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::Ma, S::Ri, S::Sa};
            r.vadi = S::Ri;
            r.samvadi = S::Pa;
            r.characteristicPhrases = {
                {S::ga, S::Ma, S::Ri, S::Sa},
                {S::Ma, S::Pa, S::dha, S::ni, S::dha, S::Pa},
                {S::Sa, S::Ri, S::ga, S::Ma, S::Ri}};
            r.timeOfDay = "Late night";
            r.mood = "Serious, meditative, grandeur";
            ragas_.push_back(r);
        }

        // --- BHAIRAVI THAAT ---
        {
            RagaDefinition r;
            r.name = "Bhairavi";
            r.thaat = "Bhairavi";
            r.aroha = {S::Sa, S::ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::ri, S::Sa};
            r.vadi = S::Ma;
            r.samvadi = S::Sa;
            r.characteristicPhrases = {
                {S::Sa, S::ri, S::ga, S::Ma},
                {S::dha, S::Pa, S::Ma, S::ga},
                {S::Ma, S::ga, S::ri, S::Sa}};
            r.timeOfDay = "Early morning / any time";
            r.mood = "Devotional, conclusion";
            ragas_.push_back(r);
        }

        // --- BHAIRAV THAAT ---
        {
            RagaDefinition r;
            r.name = "Bhairav";
            r.thaat = "Bhairav";
            r.aroha = {S::Sa, S::ri, S::Ga, S::Ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::dha, S::Pa, S::Ma, S::Ga, S::ri, S::Sa};
            r.vadi = S::dha;
            r.samvadi = S::ri;
            r.characteristicPhrases = {
                {S::ri, S::Ga, S::Ma},
                {S::dha, S::Ni, S::Sa},
                {S::Ga, S::Ma, S::Pa, S::dha}};
            r.timeOfDay = "Early morning";
            r.mood = "Serious, majestic, devotional";
            ragas_.push_back(r);
        }

        // --- KALYAN THAAT ---
        {
            RagaDefinition r;
            r.name = "Yaman";
            r.thaat = "Kalyan";
            r.aroha = {S::Sa, S::Ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::Ni;
            r.characteristicPhrases = {
                {S::Ni, S::Ri, S::Ga},
                {S::Ga, S::ma, S::Pa},
                {S::Ni, S::Ri, S::Ga, S::ma, S::Pa}};
            r.timeOfDay = "First quarter of night";
            r.mood = "Romantic, devotional, serene";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Yaman Kalyan";
            r.thaat = "Kalyan";
            r.aroha = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::Ni;
            r.characteristicPhrases = {
                {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa},
                {S::Ni, S::Dha, S::Pa, S::ma, S::Ga}};
            r.timeOfDay = "Evening";
            r.mood = "Serene, majestic";
            ragas_.push_back(r);
        }

        // --- MARWA THAAT ---
        {
            RagaDefinition r;
            r.name = "Marwa";
            r.thaat = "Marwa";
            r.aroha = {S::Sa, S::ri, S::Ga, S::ma, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi = S::Dha;
            r.samvadi = S::Ri;
            r.varjitSwaras = {S::Pa};
            r.characteristicPhrases = {
                {S::ri, S::Ga, S::ma, S::Dha},
                {S::Ni, S::Dha, S::ma, S::Ga}};
            r.timeOfDay = "Evening twilight";
            r.mood = "Restless, yearning";
            ragas_.push_back(r);
        }

        // --- POORVI THAAT ---
        {
            RagaDefinition r;
            r.name = "Poorvi";
            r.thaat = "Poorvi";
            r.aroha = {S::Sa, S::ri, S::Ga, S::ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::dha, S::Pa, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::Ni;
            r.characteristicPhrases = {
                {S::ri, S::Ga, S::ma, S::Pa},
                {S::Ni, S::dha, S::Pa}};
            r.timeOfDay = "Evening";
            r.mood = "Serious, meditative";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Puriya Dhanashri";
            r.thaat = "Poorvi";
            r.aroha = {S::Sa, S::ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi = S::Pa;
            r.samvadi = S::Sa;
            r.characteristicPhrases = {
                {S::ri, S::Ga, S::ma, S::Pa},
                {S::Dha, S::Ni, S::Sa}};
            r.timeOfDay = "Evening";
            r.mood = "Serious, devotional";
            ragas_.push_back(r);
        }

        // --- TODI THAAT ---
        {
            RagaDefinition r;
            r.name = "Todi";
            r.thaat = "Todi";
            r.aroha = {S::Sa, S::ri, S::ga, S::ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::dha, S::Pa, S::ma, S::ga, S::ri, S::Sa};
            r.vadi = S::dha;
            r.samvadi = S::ga;
            r.characteristicPhrases = {
                {S::ri, S::ga, S::ma, S::Pa},
                {S::dha, S::Ni, S::Sa},
                {S::ga, S::ma, S::dha, S::Ni}};
            r.timeOfDay = "Late morning";
            r.mood = "Pathetic, serious, meditative";
            ragas_.push_back(r);
        }

        // --- Additional popular ragas ---

        {
            RagaDefinition r;
            r.name = "Malkauns";
            r.thaat = "Bhairavi";
            r.aroha = {S::Sa, S::ga, S::Ma, S::dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::dha, S::Ma, S::ga, S::Sa};
            r.vadi = S::Ma;
            r.samvadi = S::Sa;
            r.varjitSwaras = {S::Ri, S::Pa};
            r.characteristicPhrases = {
                {S::ga, S::Ma, S::dha},
                {S::ni, S::dha, S::Ma, S::ga},
                {S::Ma, S::ga, S::Sa}};
            r.timeOfDay = "Late night";
            r.mood = "Serious, meditative, mystical";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Bageshri";
            r.thaat = "Kafi";
            r.aroha = {S::Sa, S::ga, S::Ma, S::Dha, S::ni, S::Sa};
            r.avaroha = {S::Sa, S::ni, S::Dha, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi = S::Ma;
            r.samvadi = S::Sa;
            r.varjitSwaras = {S::Pa};
            r.characteristicPhrases = {
                {S::Sa, S::ga, S::Ma, S::Dha},
                {S::ni, S::Dha, S::Ma, S::ga}};
            r.timeOfDay = "Second quarter of night";
            r.mood = "Romantic, tender";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Bihag";
            r.thaat = "Bilawal";
            r.aroha = {S::Sa, S::Ga, S::Ma, S::Pa, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::Ni;
            r.varjitSwaras = {S::Ri}; // Ri omitted in aroha
            r.characteristicPhrases = {
                {S::Sa, S::Ga, S::Ma, S::Pa},
                {S::Ga, S::Ma, S::Ni, S::Sa}};
            r.timeOfDay = "Late night";
            r.mood = "Romantic, dreamy";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Durga";
            r.thaat = "Bilawal";
            r.aroha = {S::Sa, S::Ri, S::Ma, S::Pa, S::Dha, S::Sa};
            r.avaroha = {S::Sa, S::Dha, S::Pa, S::Ma, S::Ri, S::Sa};
            r.vadi = S::Ri;
            r.samvadi = S::Pa;
            r.varjitSwaras = {S::Ga, S::Ni};
            r.characteristicPhrases = {
                {S::Sa, S::Ri, S::Ma, S::Pa},
                {S::Dha, S::Pa, S::Ma, S::Ri}};
            r.timeOfDay = "Late evening";
            r.mood = "Calm, devotional";
            ragas_.push_back(r);
        }

        {
            RagaDefinition r;
            r.name = "Hamsadhwani";
            r.thaat = "Bilawal";
            r.aroha = {S::Sa, S::Ri, S::Ga, S::Pa, S::Ni, S::Sa};
            r.avaroha = {S::Sa, S::Ni, S::Pa, S::Ga, S::Ri, S::Sa};
            r.vadi = S::Ga;
            r.samvadi = S::Ni;
            r.varjitSwaras = {S::Ma, S::Dha};
            r.characteristicPhrases = {
                {S::Ga, S::Pa, S::Ni},
                {S::Ni, S::Pa, S::Ga, S::Ri}};
            r.timeOfDay = "Evening";
            r.mood = "Auspicious, joyful";
            ragas_.push_back(r);
        }

        // --- Build name index ---
        for (size_t i = 0; i < ragas_.size(); ++i)
        {
            nameIndex_[ragas_[i].name] = i;
        }
    }

    const std::vector<RagaDefinition> &RagaDatabase::getAll() const
    {
        return ragas_;
    }

    std::optional<const RagaDefinition *> RagaDatabase::findByName(const std::string &name) const
    {
        auto it = nameIndex_.find(name);
        if (it != nameIndex_.end())
        {
            return &ragas_[it->second];
        }
        return std::nullopt;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findBySwaras(
        const std::vector<Swara> &swaras) const
    {

        std::vector<const RagaDefinition *> results;
        for (const auto &raga : ragas_)
        {
            // Check if all swaras in the query exist in the raga's aroha or avaroha
            bool allFound = true;
            for (auto s : swaras)
            {
                bool inAroha = std::find(raga.aroha.begin(), raga.aroha.end(), s) != raga.aroha.end();
                bool inAvaroha = std::find(raga.avaroha.begin(), raga.avaroha.end(), s) != raga.avaroha.end();
                if (!inAroha && !inAvaroha)
                {
                    allFound = false;
                    break;
                }
            }
            if (allFound)
            {
                results.push_back(&raga);
            }
        }
        return results;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findByThaat(const std::string &thaat) const
    {
        std::vector<const RagaDefinition *> results;
        for (const auto &raga : ragas_)
        {
            if (raga.thaat == thaat)
            {
                results.push_back(&raga);
            }
        }
        return results;
    }

    size_t RagaDatabase::size() const
    {
        return ragas_.size();
    }

} // namespace samvad
