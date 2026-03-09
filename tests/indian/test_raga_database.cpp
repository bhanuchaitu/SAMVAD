// ============================================================================
// SAMVAD — RagaDatabase Tests  (Phase 2)
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/indian/RagaDatabase.h"

using namespace samvad;

TEST_CASE("RagaDatabase loads built-in ragas", "[indian][raga_db]")
{
  RagaDatabase db;
  db.loadBuiltinRagas();

  SECTION("30 ragas total (20 Hindustani + 10 Carnatic)")
  {
    REQUIRE(db.size() == 30);
  }

  SECTION("findByName - Yaman")
  {
    auto r = db.findByName("Yaman");
    REQUIRE(r.has_value());
    REQUIRE((*r)->tradition == "hindustani");
    REQUIRE((*r)->thaat == "Kalyan");
  }

  SECTION("findById - yaman")
  {
    auto r = db.findById("yaman");
    REQUIRE(r.has_value());
    REQUIRE((*r)->name == "Yaman");
  }

  SECTION("findByTradition - carnatic returns 10")
  {
    auto carnatic = db.findByTradition("carnatic");
    REQUIRE(carnatic.size() == 10);
  }

  SECTION("findByTradition - hindustani returns 20")
  {
    auto hind = db.findByTradition("hindustani");
    REQUIRE(hind.size() == 20);
  }

  SECTION("findByThaat - Kalyan")
  {
    auto kalyan = db.findByThaat("Kalyan");
    REQUIRE(kalyan.size() >= 2);
  }
}

TEST_CASE("RagaDefinition helpers", "[indian][raga_def]")
{
  RagaDatabase db;
  db.loadBuiltinRagas();

  SECTION("Yaman hasSwara Ma (teevra)")
  {
    auto r = db.findById("yaman");
    REQUIRE(r.has_value());
    REQUIRE((*r)->hasSwara(Swara::ma));  // teevra Ma
    REQUIRE(!(*r)->hasSwara(Swara::Ma)); // shuddh Ma NOT in Yaman
  }

  SECTION("Malkauns varjya: Ri and Pa are forbidden")
  {
    auto r = db.findById("malkauns");
    REQUIRE(r.has_value());
    REQUIRE((*r)->isForbidden(Swara::Ri));
    REQUIRE((*r)->isForbidden(Swara::Pa));
    REQUIRE(!(*r)->isForbidden(Swara::Sa));
  }

  SECTION("Malkauns is audava (5-note)")
  {
    auto r = db.findById("malkauns");
    REQUIRE(r.has_value());
    REQUIRE((*r)->isAudava());
  }
}

TEST_CASE("RagaDatabase findBySwaras", "[indian][raga_db]")
{
  RagaDatabase db;
  db.loadBuiltinRagas();

  SECTION("Ragas containing teevra Ma")
  {
    auto results = db.findBySwaras({Swara::ma});
    // Yaman, Yaman Kalyan, Marwa, Poorvi, etc. all have teevra ma
    REQUIRE(results.size() >= 3);
  }
}

TEST_CASE("RagaDatabase findCompatible", "[indian][raga_db]")
{
  RagaDatabase db;
  db.loadBuiltinRagas();

  SECTION("Playing Pa excludes Marwa (Pa is varjit)")
  {
    auto compat = db.findCompatible({Swara::Pa});
    for (const auto *r : compat)
      REQUIRE(r->ragaId != "marwa");
  }
}

TEST_CASE("RagaDatabase pakad phrases present", "[indian][raga_db]")
{
  RagaDatabase db;
  db.loadBuiltinRagas();

  SECTION("Every raga has at least 1 pakad phrase")
  {
    db.forEach([](const RagaDefinition &r)
               { REQUIRE(!r.pakadPhrases.empty()); });
  }
}
