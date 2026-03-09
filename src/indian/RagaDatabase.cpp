// ============================================================================
// SAMVAD â€” RagaDatabase.cpp  (Phase 2)
// 20 Hindustani + 10 Carnatic ragas, extended struct, JSON loading
// ============================================================================
#include "samvad/indian/RagaDatabase.h"
#include <algorithm>
#include <fstream>

// nlohmann/json is optional â€” guarded so the rest still compiles without it
#if __has_include(<nlohmann/json.hpp>)
#include <nlohmann/json.hpp>
#define SAMVAD_HAS_JSON 1
#endif

namespace samvad
{

    // ========================================================================
    // RagaDefinition helpers
    // ========================================================================

    bool RagaDefinition::hasSwara(Swara s) const
    {
        auto inVec = [&](const std::vector<Swara> &v)
        {
            return std::find(v.begin(), v.end(), s) != v.end();
        };
        return inVec(aroha) || inVec(avaroha);
    }

    bool RagaDefinition::isForbidden(Swara s) const
    {
        return std::find(varjitSwaras.begin(), varjitSwaras.end(), s) != varjitSwaras.end();
    }

    bool RagaDefinition::isAudava() const
    {
        // 5-note scale: count unique swaras (excluding Sa duplicates in aroha)
        std::vector<Swara> u = aroha;
        u.erase(std::unique(u.begin(), u.end()), u.end());
        // Sa appears at start and end â€” subtract 1 duplicate
        return (u.size() == 6); // Sa + 5 others
    }

    bool RagaDefinition::isShadava() const
    {
        std::vector<Swara> u = aroha;
        u.erase(std::unique(u.begin(), u.end()), u.end());
        return (u.size() == 7); // Sa + 6 others
    }

    bool RagaDefinition::isSampurna() const
    {
        std::vector<Swara> u = aroha;
        u.erase(std::unique(u.begin(), u.end()), u.end());
        return (u.size() == 8); // Sa + 7 others
    }

    // ========================================================================
    // RagaDatabase
    // ========================================================================

    RagaDatabase::RagaDatabase() = default;
    RagaDatabase::~RagaDatabase() = default;

    // ---- Internal index builder -------------------------------------------

    void RagaDatabase::buildIndex()
    {
        nameIndex_.clear();
        idIndex_.clear();
        for (size_t i = 0; i < ragas_.size(); ++i)
        {
            nameIndex_[ragas_[i].name] = i;
            idIndex_[ragas_[i].ragaId] = i;
        }
    }

    // ---- Public API -------------------------------------------------------

    void RagaDatabase::loadBuiltinRagas()
    {
        ragas_.clear();
        loadHindustaniRagas();
        loadCarnaticRagas();
        buildIndex();
    }

    void RagaDatabase::addRaga(const RagaDefinition &def)
    {
        // Update if ragaId already exists, otherwise append
        auto it = idIndex_.find(def.ragaId);
        if (it != idIndex_.end())
        {
            ragas_[it->second] = def;
        }
        else
        {
            idIndex_[def.ragaId] = ragas_.size();
            nameIndex_[def.name] = ragas_.size();
            ragas_.push_back(def);
        }
    }

    const std::vector<RagaDefinition> &RagaDatabase::getAll() const
    {
        return ragas_;
    }

    std::optional<const RagaDefinition *> RagaDatabase::findByName(
        const std::string &name) const
    {
        auto it = nameIndex_.find(name);
        if (it != nameIndex_.end())
            return &ragas_[it->second];
        return std::nullopt;
    }

    std::optional<const RagaDefinition *> RagaDatabase::findById(
        const std::string &id) const
    {
        auto it = idIndex_.find(id);
        if (it != idIndex_.end())
            return &ragas_[it->second];
        return std::nullopt;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findByThaat(
        const std::string &thaat) const
    {
        std::vector<const RagaDefinition *> res;
        for (const auto &r : ragas_)
            if (r.thaat == thaat)
                res.push_back(&r);
        return res;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findByTradition(
        const std::string &tradition) const
    {
        std::vector<const RagaDefinition *> res;
        for (const auto &r : ragas_)
            if (r.tradition == tradition)
                res.push_back(&r);
        return res;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findBySwaras(
        const std::vector<Swara> &swaras) const
    {
        std::vector<const RagaDefinition *> res;
        for (const auto &r : ragas_)
        {
            bool ok = true;
            for (auto s : swaras)
                if (!r.hasSwara(s))
                {
                    ok = false;
                    break;
                }
            if (ok)
                res.push_back(&r);
        }
        return res;
    }

    std::vector<const RagaDefinition *> RagaDatabase::findCompatible(
        const std::vector<Swara> &played) const
    {
        std::vector<const RagaDefinition *> res;
        for (const auto &r : ragas_)
        {
            bool compatible = true;
            for (auto s : played)
                if (r.isForbidden(s))
                {
                    compatible = false;
                    break;
                }
            if (compatible)
                res.push_back(&r);
        }
        return res;
    }

    void RagaDatabase::forEach(ForEachCb cb) const
    {
        for (const auto &r : ragas_)
            cb(r);
    }

    bool RagaDatabase::loadFromJsonFile(const std::string &path)
    {
#ifdef SAMVAD_HAS_JSON
        std::ifstream f(path);
        if (!f.is_open())
            return false;

        nlohmann::json root;
        try
        {
            f >> root;
        }
        catch (...)
        {
            return false;
        }

        auto parseSwara = [](const std::string &s) -> Swara
        {
            static const std::unordered_map<std::string, Swara> lut = {
                {"Sa", Swara::Sa}, {"ri", Swara::ri}, {"Ri", Swara::Ri}, {"ga", Swara::ga}, {"Ga", Swara::Ga}, {"Ma", Swara::Ma}, {"ma", Swara::ma}, {"Pa", Swara::Pa}, {"dha", Swara::dha}, {"Dha", Swara::Dha}, {"ni", Swara::ni}, {"Ni", Swara::Ni}};
            auto it = lut.find(s);
            return it != lut.end() ? it->second : Swara::Sa;
        };

        for (const auto &jraga : root)
        {
            RagaDefinition r;
            r.ragaId = jraga.value("raga_id", "");
            r.name = jraga.value("name", "");
            r.tradition = jraga.value("tradition", "hindustani");
            r.thaat = jraga.value("thaat", jraga.value("melakarta", ""));
            r.timeOfDay = jraga.value("time_of_day", "");
            r.rasa = jraga.value("rasa", "");
            r.jati = jraga.value("jati", "");

            for (const auto &s : jraga.value("arohana", nlohmann::json::array()))
                r.aroha.push_back(parseSwara(s.get<std::string>()));
            for (const auto &s : jraga.value("avarohana", nlohmann::json::array()))
                r.avaroha.push_back(parseSwara(s.get<std::string>()));
            for (const auto &s : jraga.value("varjya_swaras", nlohmann::json::array()))
                r.varjitSwaras.push_back(parseSwara(s.get<std::string>()));

            if (jraga.contains("pakad_phrases"))
            {
                for (const auto &jp : jraga["pakad_phrases"])
                {
                    PakadPhrase pp;
                    pp.importance = jp.value("importance", 0.5f);
                    pp.frequency = jp.value("frequency", 0.5f);
                    for (const auto &s : jp.value("phrase", nlohmann::json::array()))
                        pp.swaras.push_back(parseSwara(s.get<std::string>()));
                    r.pakadPhrases.push_back(std::move(pp));
                }
            }

            addRaga(r);
        }
        return true;
#else
        (void)path;
        return false; // JSON support not compiled in
#endif
    }

    // ========================================================================
    // Built-in Hindustani ragas
    // ========================================================================

    void RagaDatabase::loadHindustaniRagas()
    {
        using S = Swara;
        auto add = [&](RagaDefinition r)
        {
            r.tradition = "hindustani";
            ragas_.push_back(std::move(r));
        };

        // --- BILAWAL THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "bilawal";
            r.name   = "Bilawal";
            r.thaat  = "Bilawal";
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Dha;  r.samvadi = S::Ga;
            r.timeOfDay = "Late morning";
            r.rasa   = "Devotional, peaceful";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Ga, S::Ri, S::Sa}, 0.8f, 0.7f},
                {{S::Pa, S::Dha, S::Ni}, 0.7f, 0.6f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "alhaiya_bilawal";
            r.name   = "Alhaiya Bilawal";
            r.thaat  = "Bilawal";
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Dha;  r.samvadi = S::Ga;
            r.varjitSwaras = {S::Ma};
            r.timeOfDay = "Late morning";
            r.rasa   = "Grand, majestic";
            r.jati   = "shadava";
            r.pakadPhrases = {
                {{S::Ga, S::Pa, S::Dha}, 0.9f, 0.8f},
                {{S::Ni, S::Dha, S::Pa}, 0.7f, 0.6f}
            };
            return r; }());

        // --- KHAMAJ THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "khamaj";
            r.name   = "Khamaj";
            r.thaat  = "Khamaj";
            r.aroha  = {S::Sa, S::Ga, S::Ma, S::Pa, S::Dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::ni;
            r.timeOfDay = "Late evening";
            r.rasa   = "Romantic, light";
            r.jati   = "shadava";
            r.pakadPhrases = {
                {{S::Sa, S::Ga, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::ni, S::Dha, S::Pa}, 0.7f, 0.6f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "des";
            r.name   = "Des";
            r.thaat  = "Khamaj";
            r.aroha  = {S::Sa, S::Ri, S::Ma, S::Pa, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ri;  r.samvadi = S::Pa;
            r.varjitSwaras = {S::Ga};
            r.timeOfDay = "Late night";
            r.rasa   = "Romantic";
            r.jati   = "shadava";
            r.pakadPhrases = {
                {{S::Ri, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::ni, S::Dha, S::Pa}, 0.7f, 0.6f}
            };
            return r; }());

        // --- KAFI THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "kafi";
            r.name   = "Kafi";
            r.thaat  = "Kafi";
            r.aroha  = {S::Sa, S::Ri, S::ga, S::Ma, S::Pa, S::Dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::Dha, S::Pa, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Sa;
            r.timeOfDay = "Late night";
            r.rasa   = "Romantic, rainy season";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::Pa, S::Ma, S::ga, S::Ri}, 0.9f, 0.8f}
            };
            return r; }());

        // --- ASAVARI THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "asavari";
            r.name   = "Asavari";
            r.thaat  = "Asavari";
            r.aroha  = {S::Sa, S::Ri, S::Ma, S::Pa, S::dha, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi   = S::dha;  r.samvadi = S::ga;
            r.varjitSwaras = {S::Ga, S::Ni};
            r.timeOfDay = "Late morning";
            r.rasa   = "Pathos, sorrow";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::dha, S::Pa, S::Ma, S::ga}, 0.9f, 0.8f},
                {{S::Ma, S::Pa, S::dha}, 0.7f, 0.6f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "darbari_kanada";
            r.name   = "Darbari Kanada";
            r.thaat  = "Asavari";
            r.aroha  = {S::Sa, S::Ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::Ma, S::Ri, S::Sa};
            r.vadi   = S::Ri;  r.samvadi = S::Pa;
            r.timeOfDay = "Late night";
            r.rasa   = "Serious, meditative, grandeur";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::Ri, S::Sa}, 0.9f, 0.8f},
                {{S::Ma, S::Pa, S::dha, S::ni, S::dha, S::Pa}, 0.9f, 0.7f},
                {{S::Sa, S::Ri, S::ga, S::Ma, S::Ri}, 0.8f, 0.6f}
            };
            return r; }());

        // --- BHAIRAVI THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "bhairavi";
            r.name   = "Bhairavi";
            r.thaat  = "Bhairavi";
            r.aroha  = {S::Sa, S::ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::ri, S::Sa};
            r.vadi   = S::Ma;  r.samvadi = S::Sa;
            r.timeOfDay = "Early morning / any time";
            r.rasa   = "Devotional, conclusion";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Sa, S::ri, S::ga, S::Ma}, 0.8f, 0.7f},
                {{S::dha, S::Pa, S::Ma, S::ga}, 0.8f, 0.7f},
                {{S::Ma, S::ga, S::ri, S::Sa}, 0.9f, 0.8f}
            };
            return r; }());

        // --- BHAIRAV THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "bhairav";
            r.name   = "Bhairav";
            r.thaat  = "Bhairav";
            r.aroha  = {S::Sa, S::ri, S::Ga, S::Ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::dha, S::Pa, S::Ma, S::Ga, S::ri, S::Sa};
            r.vadi   = S::dha;  r.samvadi = S::ri;
            r.timeOfDay = "Early morning";
            r.rasa   = "Serious, majestic, devotional";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ri, S::Ga, S::Ma}, 0.9f, 0.8f},
                {{S::dha, S::Ni, S::Sa}, 0.8f, 0.7f},
                {{S::Ga, S::Ma, S::Pa, S::dha}, 0.7f, 0.6f}
            };
            return r; }());

        // --- KALYAN THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "yaman";
            r.name   = "Yaman";
            r.thaat  = "Kalyan";
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.timeOfDay = "First quarter of night";
            r.rasa   = "Romantic, devotional, serene";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Ni, S::Ri, S::Ga}, 0.9f, 0.8f},
                {{S::Ga, S::ma, S::Pa}, 0.9f, 0.8f},
                {{S::Ni, S::Ri, S::Ga, S::ma, S::Pa}, 0.8f, 0.6f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "yaman_kalyan";
            r.name   = "Yaman Kalyan";
            r.thaat  = "Kalyan";
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.timeOfDay = "Evening";
            r.rasa   = "Serene, majestic";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Sa, S::Ri, S::Ga, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::Ni, S::Dha, S::Pa, S::ma, S::Ga}, 0.8f, 0.7f}
            };
            return r; }());

        // --- MARWA THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "marwa";
            r.name   = "Marwa";
            r.thaat  = "Marwa";
            r.aroha  = {S::Sa, S::ri, S::Ga, S::ma, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi   = S::Dha;  r.samvadi = S::Ri;
            r.varjitSwaras = {S::Pa};
            r.timeOfDay = "Evening twilight";
            r.rasa   = "Restless, yearning";
            r.jati   = "shadava";
            r.pakadPhrases = {
                {{S::ri, S::Ga, S::ma, S::Dha}, 0.9f, 0.8f},
                {{S::Ni, S::Dha, S::ma, S::Ga}, 0.8f, 0.7f}
            };
            return r; }());

        // --- POORVI THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "poorvi";
            r.name   = "Poorvi";
            r.thaat  = "Poorvi";
            r.aroha  = {S::Sa, S::ri, S::Ga, S::ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::dha, S::Pa, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.timeOfDay = "Evening";
            r.rasa   = "Serious, meditative";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ri, S::Ga, S::ma, S::Pa}, 0.8f, 0.7f},
                {{S::Ni, S::dha, S::Pa}, 0.7f, 0.6f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "puriya_dhanashri";
            r.name   = "Puriya Dhanashri";
            r.thaat  = "Poorvi";
            r.aroha  = {S::Sa, S::ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Sa;
            r.timeOfDay = "Evening";
            r.rasa   = "Serious, devotional";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ri, S::Ga, S::ma, S::Pa}, 0.9f, 0.8f},
                {{S::Dha, S::Ni, S::Sa}, 0.8f, 0.7f}
            };
            return r; }());

        // --- TODI THAAT ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "todi_hindustani";
            r.name   = "Todi";
            r.thaat  = "Todi";
            r.aroha  = {S::Sa, S::ri, S::ga, S::ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::dha, S::Pa, S::ma, S::ga, S::ri, S::Sa};
            r.vadi   = S::dha;  r.samvadi = S::ga;
            r.timeOfDay = "Late morning";
            r.rasa   = "Pathetic, serious, meditative";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ri, S::ga, S::ma, S::Pa}, 0.9f, 0.8f},
                {{S::dha, S::Ni, S::Sa}, 0.8f, 0.7f},
                {{S::ga, S::ma, S::dha, S::Ni}, 0.8f, 0.6f}
            };
            return r; }());

        // --- Additional popular ragas ---
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "malkauns";
            r.name   = "Malkauns";
            r.thaat  = "Bhairavi";
            r.aroha  = {S::Sa, S::ga, S::Ma, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Ma, S::ga, S::Sa};
            r.vadi   = S::Ma;  r.samvadi = S::Sa;
            r.varjitSwaras = {S::Ri, S::Pa};
            r.timeOfDay = "Late night";
            r.rasa   = "Serious, meditative, mystical";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::dha}, 0.9f, 0.8f},
                {{S::ni, S::dha, S::Ma, S::ga}, 0.8f, 0.7f},
                {{S::Ma, S::ga, S::Sa}, 0.8f, 0.7f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "bageshri";
            r.name   = "Bageshri";
            r.thaat  = "Kafi";
            r.aroha  = {S::Sa, S::ga, S::Ma, S::Dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::Dha, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi   = S::Ma;  r.samvadi = S::Sa;
            r.varjitSwaras = {S::Pa};
            r.timeOfDay = "Second quarter of night";
            r.rasa   = "Romantic, tender";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Sa, S::ga, S::Ma, S::Dha}, 0.9f, 0.8f},
                {{S::ni, S::Dha, S::Ma, S::ga}, 0.8f, 0.7f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "bihag";
            r.name   = "Bihag";
            r.thaat  = "Bilawal";
            r.aroha  = {S::Sa, S::Ga, S::Ma, S::Pa, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.varjitSwaras = {S::Ri};
            r.timeOfDay = "Late night";
            r.rasa   = "Romantic, dreamy";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Sa, S::Ga, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::Ga, S::Ma, S::Ni, S::Sa}, 0.8f, 0.7f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "durga";
            r.name   = "Durga";
            r.thaat  = "Bilawal";
            r.aroha  = {S::Sa, S::Ri, S::Ma, S::Pa, S::Dha, S::Sa};
            r.avaroha= {S::Sa, S::Dha, S::Pa, S::Ma, S::Ri, S::Sa};
            r.vadi   = S::Ri;  r.samvadi = S::Pa;
            r.varjitSwaras = {S::Ga, S::Ni};
            r.timeOfDay = "Late evening";
            r.rasa   = "Calm, devotional";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Sa, S::Ri, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::Dha, S::Pa, S::Ma, S::Ri}, 0.8f, 0.7f}
            };
            return r; }());

        add([&]
            {
            RagaDefinition r;
            r.ragaId = "hamsadhwani_hindustani";
            r.name   = "Hamsadhwani";
            r.thaat  = "Bilawal";
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Pa, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Pa, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.varjitSwaras = {S::Ma, S::Dha};
            r.timeOfDay = "Evening";
            r.rasa   = "Auspicious, joyful";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Ga, S::Pa, S::Ni}, 0.9f, 0.8f},
                {{S::Ni, S::Pa, S::Ga, S::Ri}, 0.8f, 0.7f}
            };
            return r; }());
    }

    // ========================================================================
    // Built-in Carnatic ragas
    // ========================================================================

    void RagaDatabase::loadCarnaticRagas()
    {
        using S = Swara;
        auto add = [&](RagaDefinition r)
        {
            r.tradition = "carnatic";
            ragas_.push_back(std::move(r));
        };

        // Shankarabharana (29th melakarta â€” Carnatic major)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "shankarabharana";
            r.name   = "Shankarabharana";
            r.thaat  = "Shankarabharana";
            r.melakarataId = 29;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Dha;  r.samvadi = S::Ga;
            r.timeOfDay = "Late morning";
            r.rasa   = "Devotional, peaceful";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Ga, S::Ri, S::Sa}, 0.8f, 0.7f},
                {{S::Pa, S::Dha, S::Ni, S::Sa}, 0.8f, 0.7f}
            };
            return r; }());

        // Kalyani (65th melakarta â€” Carnatic equivalent of Yaman)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "kalyani";
            r.name   = "Kalyani";
            r.thaat  = "Kalyani";
            r.melakarataId = 65;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::ma, S::Pa, S::Dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Dha, S::Pa, S::ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.timeOfDay = "Evening";
            r.rasa   = "Serene, devotional";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Ni, S::Ri, S::Ga}, 0.9f, 0.8f},
                {{S::Ga, S::ma, S::Pa}, 0.9f, 0.8f}
            };
            return r; }());

        // Todi (Carnatic â€” 8th melakarta)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "todi_carnatic";
            r.name   = "Todi (Carnatic)";
            r.thaat  = "Hanumatodi";
            r.melakarataId = 8;
            r.aroha  = {S::Sa, S::ri, S::ga, S::Ma, S::Pa, S::dha, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::dha, S::Pa, S::Ma, S::ga, S::ri, S::Sa};
            r.vadi   = S::dha;  r.samvadi = S::ga;
            r.timeOfDay = "Late morning";
            r.rasa   = "Pathos, devotional";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::Pa, S::dha}, 0.9f, 0.8f},
                {{S::Ni, S::dha, S::Pa, S::Ma}, 0.8f, 0.7f}
            };
            return r; }());

        // Charukesi (26th melakarta)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "charukesi";
            r.name   = "Charukesi";
            r.thaat  = "Charukesi";
            r.melakarataId = 26;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Ri;
            r.timeOfDay = "Any time";
            r.rasa   = "Pathos, love";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::Ga, S::Ma, S::Pa, S::dha}, 0.9f, 0.8f},
                {{S::ni, S::dha, S::Pa, S::Ma}, 0.8f, 0.7f}
            };
            return r; }());

        // Mohanam (Carnatic pentatonic)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "mohanam";
            r.name   = "Mohanam";
            r.thaat  = "Harikambhoji";
            r.melakarataId = 28;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Pa, S::Dha, S::Sa};
            r.avaroha= {S::Sa, S::Dha, S::Pa, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Dha;
            r.varjitSwaras = {S::Ma, S::Ni};
            r.timeOfDay = "Evening";
            r.rasa   = "Bright, joyful, heroic";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Ri, S::Ga, S::Pa}, 0.9f, 0.8f},
                {{S::Dha, S::Pa, S::Ga, S::Ri}, 0.8f, 0.7f}
            };
            return r; }());

        // Hindolam (Carnatic)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "hindolam";
            r.name   = "Hindolam";
            r.thaat  = "Natabhairavi";
            r.melakarataId = 20;
            r.aroha  = {S::Sa, S::ga, S::Ma, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Ma, S::ga, S::Sa};
            r.vadi   = S::Ma;  r.samvadi = S::Sa;
            r.varjitSwaras = {S::Ri, S::Pa};
            r.timeOfDay = "Late night";
            r.rasa   = "Meditative, serene";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::dha}, 0.9f, 0.8f},
                {{S::ni, S::dha, S::Ma, S::ga}, 0.8f, 0.7f}
            };
            return r; }());

        // Hamsadhwani (Carnatic)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "hamsadhwani_carnatic";
            r.name   = "Hamsadhwani (Carnatic)";
            r.thaat  = "Shankarabharana";
            r.melakarataId = 29;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Pa, S::Ni, S::Sa};
            r.avaroha= {S::Sa, S::Ni, S::Pa, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Ga;  r.samvadi = S::Ni;
            r.varjitSwaras = {S::Ma, S::Dha};
            r.timeOfDay = "Evening";
            r.rasa   = "Auspicious, joyful";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::Ga, S::Pa, S::Ni, S::Sa}, 0.9f, 0.8f},
                {{S::Ni, S::Pa, S::Ga, S::Ri}, 0.8f, 0.7f}
            };
            return r; }());

        // Kambhoji (28th melakarta janya)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "kambhoji";
            r.name   = "Kambhoji";
            r.thaat  = "Harikambhoji";
            r.melakarataId = 28;
            r.aroha  = {S::Sa, S::Ri, S::Ga, S::Ma, S::Pa, S::Dha, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::Dha, S::Pa, S::Ma, S::Ga, S::Ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Ri;
            r.timeOfDay = "Late evening";
            r.rasa   = "Heroic, romantic";
            r.jati   = "shadava";
            r.pakadPhrases = {
                {{S::Ga, S::Ma, S::Pa, S::Dha}, 0.9f, 0.8f},
                {{S::ni, S::Dha, S::Pa, S::Ma}, 0.8f, 0.7f}
            };
            return r; }());

        // Natabhairavi (20th melakarta)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "natabhairavi";
            r.name   = "Natabhairavi";
            r.thaat  = "Natabhairavi";
            r.melakarataId = 20;
            r.aroha  = {S::Sa, S::Ri, S::ga, S::Ma, S::Pa, S::dha, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::dha, S::Pa, S::Ma, S::ga, S::Ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Sa;
            r.timeOfDay = "Late night";
            r.rasa   = "Pathos, devotional";
            r.jati   = "sampurna";
            r.pakadPhrases = {
                {{S::ga, S::Ma, S::Pa}, 0.8f, 0.7f},
                {{S::dha, S::ni, S::Sa}, 0.8f, 0.7f}
            };
            return r; }());

        // Revati (Carnatic pentatonic)
        add([&]
            {
            RagaDefinition r;
            r.ragaId = "revati";
            r.name   = "Revati";
            r.thaat  = "Hanumatodi";
            r.melakarataId = 8;
            r.aroha  = {S::Sa, S::ri, S::Ma, S::Pa, S::ni, S::Sa};
            r.avaroha= {S::Sa, S::ni, S::Pa, S::Ma, S::ri, S::Sa};
            r.vadi   = S::Pa;  r.samvadi = S::Sa;
            r.varjitSwaras = {S::Ga, S::Dha};
            r.timeOfDay = "Evening / night";
            r.rasa   = "Devotional, gentle";
            r.jati   = "audava";
            r.pakadPhrases = {
                {{S::ri, S::Ma, S::Pa, S::ni}, 0.9f, 0.8f},
                {{S::ni, S::Pa, S::Ma, S::ri}, 0.8f, 0.7f}
            };
            return r; }());
    }

} // namespace samvad
