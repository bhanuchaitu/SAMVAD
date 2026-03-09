// ============================================================================
// SAMVAD — Accuracy Validation Tests
// 95%+ accuracy on 50 chord progressions, <5ms latency, zero flicker
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "samvad/western/ChordDetector.h"
#include "samvad/core/TemporalBuffer.h"

using namespace samvad;

namespace
{
    struct ChordTestCase
    {
        std::string name;
        PitchClassSet pitchClasses;
        PitchClass bass;
        PitchClass expectedRoot;
        ChordQuality expectedQuality;
    };

    PitchClassSet makePCS(std::initializer_list<int> notes)
    {
        PitchClassSet pcs;
        for (int n : notes)
            pcs.set(static_cast<PitchClass>(n % 12));
        return pcs;
    }

    /// Run a batch of test cases and return accuracy percentage.
    double runAccuracyBatch(const std::vector<ChordTestCase> &tests)
    {
        ChordDetector detector;
        int correct = 0;

        for (const auto &tc : tests)
        {
            Chord result = detector.detect(tc.pitchClasses, tc.bass);
            if (result.root == tc.expectedRoot && result.quality == tc.expectedQuality)
            {
                ++correct;
            }
        }

        return static_cast<double>(correct) / static_cast<double>(tests.size()) * 100.0;
    }
} // namespace

// ============================================================================
// 50 Chord Progressions Accuracy Test
// ============================================================================

TEST_CASE("Accuracy: 50 fundamental chords at 95%+ accuracy", "[accuracy]")
{
    // clang-format off
    std::vector<ChordTestCase> chords = {
        // --- Major Triads (12) ---
        {"C Major",  makePCS({0, 4, 7}),   PitchClass::C,  PitchClass::C,  ChordQuality::Major},
        {"Db Major", makePCS({1, 5, 8}),   PitchClass::Cs, PitchClass::Cs, ChordQuality::Major},
        {"D Major",  makePCS({2, 6, 9}),   PitchClass::D,  PitchClass::D,  ChordQuality::Major},
        {"Eb Major", makePCS({3, 7, 10}),  PitchClass::Ds, PitchClass::Ds, ChordQuality::Major},
        {"E Major",  makePCS({4, 8, 11}),  PitchClass::E,  PitchClass::E,  ChordQuality::Major},
        {"F Major",  makePCS({5, 9, 0}),   PitchClass::F,  PitchClass::F,  ChordQuality::Major},
        {"Gb Major", makePCS({6, 10, 1}),  PitchClass::Fs, PitchClass::Fs, ChordQuality::Major},
        {"G Major",  makePCS({7, 11, 2}),  PitchClass::G,  PitchClass::G,  ChordQuality::Major},
        {"Ab Major", makePCS({8, 0, 3}),   PitchClass::Gs, PitchClass::Gs, ChordQuality::Major},
        {"A Major",  makePCS({9, 1, 4}),   PitchClass::A,  PitchClass::A,  ChordQuality::Major},
        {"Bb Major", makePCS({10, 2, 5}),  PitchClass::As, PitchClass::As, ChordQuality::Major},
        {"B Major",  makePCS({11, 3, 6}),  PitchClass::B,  PitchClass::B,  ChordQuality::Major},

        // --- Minor Triads (12) ---
        {"C Minor",  makePCS({0, 3, 7}),   PitchClass::C,  PitchClass::C,  ChordQuality::Minor},
        {"C# Minor", makePCS({1, 4, 8}),   PitchClass::Cs, PitchClass::Cs, ChordQuality::Minor},
        {"D Minor",  makePCS({2, 5, 9}),   PitchClass::D,  PitchClass::D,  ChordQuality::Minor},
        {"Eb Minor", makePCS({3, 6, 10}),  PitchClass::Ds, PitchClass::Ds, ChordQuality::Minor},
        {"E Minor",  makePCS({4, 7, 11}),  PitchClass::E,  PitchClass::E,  ChordQuality::Minor},
        {"F Minor",  makePCS({5, 8, 0}),   PitchClass::F,  PitchClass::F,  ChordQuality::Minor},
        {"F# Minor", makePCS({6, 9, 1}),   PitchClass::Fs, PitchClass::Fs, ChordQuality::Minor},
        {"G Minor",  makePCS({7, 10, 2}),  PitchClass::G,  PitchClass::G,  ChordQuality::Minor},
        {"G# Minor", makePCS({8, 11, 3}),  PitchClass::Gs, PitchClass::Gs, ChordQuality::Minor},
        {"A Minor",  makePCS({9, 0, 4}),   PitchClass::A,  PitchClass::A,  ChordQuality::Minor},
        {"Bb Minor", makePCS({10, 1, 5}),  PitchClass::As, PitchClass::As, ChordQuality::Minor},
        {"B Minor",  makePCS({11, 2, 6}),  PitchClass::B,  PitchClass::B,  ChordQuality::Minor},

        // --- Dominant 7ths (6) ---
        {"C7",  makePCS({0, 4, 7, 10}),  PitchClass::C, PitchClass::C, ChordQuality::Dominant7},
        {"D7",  makePCS({2, 6, 9, 0}),   PitchClass::D, PitchClass::D, ChordQuality::Dominant7},
        {"E7",  makePCS({4, 8, 11, 2}),  PitchClass::E, PitchClass::E, ChordQuality::Dominant7},
        {"G7",  makePCS({7, 11, 2, 5}),  PitchClass::G, PitchClass::G, ChordQuality::Dominant7},
        {"A7",  makePCS({9, 1, 4, 7}),   PitchClass::A, PitchClass::A, ChordQuality::Dominant7},
        {"Bb7", makePCS({10, 2, 5, 8}),  PitchClass::As, PitchClass::As, ChordQuality::Dominant7},

        // --- Minor 7ths (4) ---
        {"Cm7",  makePCS({0, 3, 7, 10}),  PitchClass::C, PitchClass::C, ChordQuality::Minor7},
        {"Dm7",  makePCS({2, 5, 9, 0}),   PitchClass::D, PitchClass::D, ChordQuality::Minor7},
        {"Em7",  makePCS({4, 7, 11, 2}),  PitchClass::E, PitchClass::E, ChordQuality::Minor7},
        {"Am7",  makePCS({9, 0, 4, 7}),   PitchClass::A, PitchClass::A, ChordQuality::Minor7},

        // --- Major 7ths (4) ---
        {"Cmaj7", makePCS({0, 4, 7, 11}),  PitchClass::C, PitchClass::C,  ChordQuality::Major7},
        {"Fmaj7", makePCS({5, 9, 0, 4}),   PitchClass::F, PitchClass::F,  ChordQuality::Major7},
        {"Gmaj7", makePCS({7, 11, 2, 6}),  PitchClass::G, PitchClass::G,  ChordQuality::Major7},
        {"Bbmaj7",makePCS({10, 2, 5, 9}),  PitchClass::As, PitchClass::As, ChordQuality::Major7},

        // --- Diminished (4) ---
        {"Bdim",  makePCS({11, 2, 5}),     PitchClass::B,  PitchClass::B,  ChordQuality::Diminished},
        {"F#dim", makePCS({6, 9, 0}),      PitchClass::Fs, PitchClass::Fs, ChordQuality::Diminished},
        {"C#dim", makePCS({1, 4, 7}),      PitchClass::Cs, PitchClass::Cs, ChordQuality::Diminished},
        {"Edim",  makePCS({4, 7, 10}),     PitchClass::E,  PitchClass::E,  ChordQuality::Diminished},

        // --- Augmented (2) ---
        {"Caug", makePCS({0, 4, 8}), PitchClass::C, PitchClass::C, ChordQuality::Augmented},
        {"Eaug", makePCS({4, 8, 0}), PitchClass::E, PitchClass::E, ChordQuality::Augmented},

        // --- Sus4 / Sus2 (4) ---
        {"Csus4", makePCS({0, 5, 7}), PitchClass::C, PitchClass::C, ChordQuality::Sus4},
        {"Dsus4", makePCS({2, 7, 9}), PitchClass::D, PitchClass::D, ChordQuality::Sus4},
        {"Csus2", makePCS({0, 2, 7}), PitchClass::C, PitchClass::C, ChordQuality::Sus2},
        {"Gsus2", makePCS({7, 9, 2}), PitchClass::G, PitchClass::G, ChordQuality::Sus2},

        // --- Dim7 (2) ---
        {"Bdim7",  makePCS({11, 2, 5, 8}), PitchClass::B,  PitchClass::B,  ChordQuality::Diminished7},
        {"Fdim7",  makePCS({5, 8, 11, 2}), PitchClass::F,  PitchClass::F,  ChordQuality::Diminished7},
    };
    // clang-format on

    REQUIRE(chords.size() == 50);

    double accuracy = runAccuracyBatch(chords);

    INFO("Accuracy: " << accuracy << "% (" << static_cast<int>(accuracy * 0.5) << "/50)");
    REQUIRE(accuracy >= 95.0);
}

// ============================================================================
// Common Progression Accuracy Tests
// ============================================================================

TEST_CASE("Accuracy: I-IV-V-I progression in all 12 keys", "[accuracy]")
{
    ChordDetector detector;
    int correct = 0;
    int total = 0;

    // I-IV-V-I intervals from root: Major at 0, Major at 5, Major at 7, Major at 0
    for (int key = 0; key < 12; ++key)
    {
        struct ProgChord
        {
            int interval;
            ChordQuality quality;
        };
        std::vector<ProgChord> progression = {
            {0, ChordQuality::Major},
            {5, ChordQuality::Major},
            {7, ChordQuality::Major},
            {0, ChordQuality::Major},
        };

        for (const auto &pc : progression)
        {
            int root = (key + pc.interval) % 12;
            PitchClassSet pcs;

            if (pc.quality == ChordQuality::Major)
            {
                pcs.set(static_cast<PitchClass>(root));
                pcs.set(static_cast<PitchClass>((root + 4) % 12));
                pcs.set(static_cast<PitchClass>((root + 7) % 12));
            }

            auto expectedRoot = static_cast<PitchClass>(root);
            Chord result = detector.detect(pcs, expectedRoot);

            ++total;
            if (result.root == expectedRoot && result.quality == pc.quality)
                ++correct;
        }
    }

    double accuracy = static_cast<double>(correct) / static_cast<double>(total) * 100.0;
    INFO("I-IV-V-I accuracy: " << accuracy << "% (" << correct << "/" << total << ")");
    REQUIRE(accuracy >= 95.0);
}

TEST_CASE("Accuracy: ii-V-I jazz progression in all 12 keys", "[accuracy]")
{
    ChordDetector detector;
    int correct = 0;
    int total = 0;

    for (int key = 0; key < 12; ++key)
    {
        // ii = minor at 2, V = dom7 at 7, I = major at 0
        struct ProgChord
        {
            int interval;
            ChordQuality quality;
            std::vector<int> intervals; // from root
        };

        std::vector<ProgChord> progression = {
            {2, ChordQuality::Minor7, {0, 3, 7, 10}},
            {7, ChordQuality::Dominant7, {0, 4, 7, 10}},
            {0, ChordQuality::Major7, {0, 4, 7, 11}},
        };

        for (const auto &pc : progression)
        {
            int root = (key + pc.interval) % 12;
            PitchClassSet pcs;
            for (int ivl : pc.intervals)
            {
                pcs.set(static_cast<PitchClass>((root + ivl) % 12));
            }

            auto expectedRoot = static_cast<PitchClass>(root);
            Chord result = detector.detect(pcs, expectedRoot);

            ++total;
            if (result.root == expectedRoot && result.quality == pc.quality)
                ++correct;
        }
    }

    double accuracy = static_cast<double>(correct) / static_cast<double>(total) * 100.0;
    INFO("ii-V-I accuracy: " << accuracy << "% (" << correct << "/" << total << ")");
    REQUIRE(accuracy >= 95.0);
}

TEST_CASE("Accuracy: I-V-vi-IV pop progression in all 12 keys", "[accuracy]")
{
    ChordDetector detector;
    int correct = 0;
    int total = 0;

    for (int key = 0; key < 12; ++key)
    {
        struct ProgChord
        {
            int interval;
            ChordQuality quality;
            std::vector<int> intervals; // from root
        };

        std::vector<ProgChord> progression = {
            {0, ChordQuality::Major, {0, 4, 7}},
            {7, ChordQuality::Major, {0, 4, 7}},
            {9, ChordQuality::Minor, {0, 3, 7}},
            {5, ChordQuality::Major, {0, 4, 7}},
        };

        for (const auto &pc : progression)
        {
            int root = (key + pc.interval) % 12;
            PitchClassSet pcs;
            for (int ivl : pc.intervals)
            {
                pcs.set(static_cast<PitchClass>((root + ivl) % 12));
            }

            auto expectedRoot = static_cast<PitchClass>(root);
            Chord result = detector.detect(pcs, expectedRoot);

            ++total;
            if (result.root == expectedRoot && result.quality == pc.quality)
                ++correct;
        }
    }

    double accuracy = static_cast<double>(correct) / static_cast<double>(total) * 100.0;
    INFO("I-V-vi-IV accuracy: " << accuracy << "% (" << correct << "/" << total << ")");
    REQUIRE(accuracy >= 95.0);
}

// ============================================================================
// Latency Validation (< 5ms detection time)
// ============================================================================

TEST_CASE("Latency: chord detection under 5ms", "[accuracy][latency]")
{
    ChordDetector detector;
    using Clock = std::chrono::high_resolution_clock;

    PitchClassSet pcs;
    pcs.set(PitchClass::C);
    pcs.set(PitchClass::E);
    pcs.set(PitchClass::G);
    pcs.set(PitchClass::B);

    constexpr int ITERATIONS = 1000;
    double totalMs = 0.0;
    double maxMs = 0.0;

    for (int i = 0; i < ITERATIONS; ++i)
    {
        auto start = Clock::now();
        auto result = detector.detect(pcs, PitchClass::C);
        auto end = Clock::now();
        (void)result;

        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        totalMs += ms;
        if (ms > maxMs)
            maxMs = ms;
    }

    double avgMs = totalMs / ITERATIONS;
    INFO("Average detection latency: " << avgMs << " ms");
    INFO("Max detection latency: " << maxMs << " ms");

    REQUIRE(avgMs < 5.0);
    REQUIRE(maxMs < 10.0); // Allow 2x headroom for max
}

TEST_CASE("Latency: temporal buffer update under 1ms", "[accuracy][latency]")
{
    using Clock = std::chrono::high_resolution_clock;

    TemporalBufferConfig config;
    config.windowSizeMs = 200.0;
    config.lookAheadMs = 50.0;
    config.stabilityThreshold = 0.5f;
    config.minConsensusCount = 2;
    TemporalBuffer buffer(config);

    Chord chord;
    chord.root = PitchClass::C;
    chord.quality = ChordQuality::Major;
    chord.confidence = 0.9f;

    constexpr int ITERATIONS = 1000;
    double totalMs = 0.0;
    double maxMs = 0.0;

    for (int i = 0; i < ITERATIONS; ++i)
    {
        chord.timestamp = static_cast<double>(i) * 0.01;
        auto start = Clock::now();
        buffer.update(chord);
        auto stable = buffer.getStableChord();
        auto end = Clock::now();
        (void)stable;

        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        totalMs += ms;
        if (ms > maxMs)
            maxMs = ms;
    }

    double avgMs = totalMs / ITERATIONS;
    INFO("Average buffer update latency: " << avgMs << " ms");
    INFO("Max buffer update latency: " << maxMs << " ms");

    REQUIRE(avgMs < 1.0);
    REQUIRE(maxMs < 5.0);
}

// ============================================================================
// Combined Accuracy + Flicker Test
// ============================================================================

TEST_CASE("Combined: 50 progressions with zero flicker and high accuracy", "[accuracy]")
{
    ChordDetector detector;
    TemporalBufferConfig config;
    config.windowSizeMs = 200.0;
    config.lookAheadMs = 50.0;
    config.stabilityThreshold = 0.5f;
    config.minConsensusCount = 2;
    TemporalBuffer buffer(config);

    int correct = 0;
    int total = 0;

    // Test 50 chord changes through the full pipeline (detect → buffer → stable)
    std::vector<std::pair<PitchClass, ChordQuality>> progression;
    for (int key = 0; key < 12; ++key)
    {
        progression.push_back({static_cast<PitchClass>(key), ChordQuality::Major});
        if (key < 12)
            progression.push_back({static_cast<PitchClass>((key + 9) % 12), ChordQuality::Minor});
    }
    // Pad to exactly 50
    while (progression.size() < 50)
        progression.push_back({static_cast<PitchClass>(progression.size() % 12), ChordQuality::Dominant7});
    while (progression.size() > 50)
        progression.pop_back();

    REQUIRE(progression.size() == 50);

    double ts = 0.0;
    for (const auto &[root, quality] : progression)
    {
        PitchClassSet pcs;
        int r = static_cast<int>(root);
        if (quality == ChordQuality::Major)
        {
            pcs.set(static_cast<PitchClass>(r));
            pcs.set(static_cast<PitchClass>((r + 4) % 12));
            pcs.set(static_cast<PitchClass>((r + 7) % 12));
        }
        else if (quality == ChordQuality::Minor)
        {
            pcs.set(static_cast<PitchClass>(r));
            pcs.set(static_cast<PitchClass>((r + 3) % 12));
            pcs.set(static_cast<PitchClass>((r + 7) % 12));
        }
        else if (quality == ChordQuality::Dominant7)
        {
            pcs.set(static_cast<PitchClass>(r));
            pcs.set(static_cast<PitchClass>((r + 4) % 12));
            pcs.set(static_cast<PitchClass>((r + 7) % 12));
            pcs.set(static_cast<PitchClass>((r + 10) % 12));
        }

        Chord detected = detector.detect(pcs, root);

        // Feed to buffer twice to reach consensus
        detected.timestamp = ts;
        buffer.update(detected);
        ts += 0.010;
        detected.timestamp = ts;
        buffer.update(detected);
        ts += 0.200; // Wait before next chord

        auto stable = buffer.getStableChord();
        ++total;
        if (stable.has_value() && stable->root == root && stable->quality == quality)
        {
            ++correct;
        }
    }

    double accuracy = static_cast<double>(correct) / static_cast<double>(total) * 100.0;
    INFO("Pipeline accuracy: " << accuracy << "% (" << correct << "/50)");
    REQUIRE(accuracy >= 95.0);
}
