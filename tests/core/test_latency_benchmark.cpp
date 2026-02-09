// ============================================================================
// SAMVAD — Latency Benchmark Tests
// Baseline latency profiling: <5ms per detection cycle
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "samvad/core/LatencyProfiler.h"
#include "samvad/western/ChordDetector.h"
#include "samvad/core/TemporalBuffer.h"
#include "samvad/core/UIMessageQueue.h"

#include <chrono>
#include <thread>
#include <vector>

using namespace samvad;

// ============================================================================
// LatencyProfiler Unit Tests
// ============================================================================

TEST_CASE("LatencyProfiler: basic recording", "[latency][benchmark]")
{
    LatencyProfiler profiler;

    profiler.record(1, 1.5, "test");
    profiler.record(2, 2.0, "test");
    profiler.record(3, 1.0, "test");

    auto stats = profiler.getStats("test");
    REQUIRE(stats.sampleCount == 3);
    REQUIRE(stats.min <= 1.0);
    REQUIRE(stats.max >= 2.0);
}

TEST_CASE("LatencyProfiler: per-label isolation", "[latency][benchmark]")
{
    LatencyProfiler profiler;

    profiler.record(1, 1.0, "western");
    profiler.record(2, 5.0, "indian");

    auto westernStats = profiler.getStats("western");
    auto indianStats = profiler.getStats("indian");

    REQUIRE(westernStats.sampleCount == 1);
    REQUIRE(indianStats.sampleCount == 1);
    REQUIRE_THAT(westernStats.avg, Catch::Matchers::WithinAbs(1.0, 0.1));
    REQUIRE_THAT(indianStats.avg, Catch::Matchers::WithinAbs(5.0, 0.1));
}

TEST_CASE("LatencyProfiler: threshold overshoot tracking", "[latency][benchmark]")
{
    LatencyProfiler profiler;
    profiler.setThresholdMs(5.0);

    // 3 under threshold, 2 over
    profiler.record(1, 2.0, "test");
    profiler.record(2, 3.0, "test");
    profiler.record(3, 4.0, "test");
    profiler.record(4, 6.0, "test"); // Over
    profiler.record(5, 8.0, "test"); // Over

    auto stats = profiler.getStats("test");
    REQUIRE(stats.overshoots == 2);
    REQUIRE_THAT(stats.passRate(), Catch::Matchers::WithinAbs(60.0, 0.1));
}

TEST_CASE("LatencyProfiler: percentile computation", "[latency][benchmark]")
{
    LatencyProfiler profiler;

    // Feed 100 samples: 1.0..100.0 ms
    for (int i = 1; i <= 100; ++i)
    {
        profiler.record(static_cast<uint64_t>(i), static_cast<double>(i), "test");
    }

    auto stats = profiler.getStats("test");
    REQUIRE(stats.sampleCount == 100);
    REQUIRE(stats.min <= 1.0);
    REQUIRE(stats.max >= 100.0);

    // p95 should be around 95
    REQUIRE(stats.p95 >= 90.0);
    REQUIRE(stats.p95 <= 100.0);

    // p99 should be around 99
    REQUIRE(stats.p99 >= 95.0);
    REQUIRE(stats.p99 <= 100.0);

    // Median should be around 50
    REQUIRE(stats.median >= 40.0);
    REQUIRE(stats.median <= 60.0);
}

TEST_CASE("LatencyProfiler: ScopedLatencyMeasure RAII", "[latency][benchmark]")
{
    LatencyProfiler profiler;

    {
        ScopedLatencyMeasure measure(profiler, "scoped_test");
        // Simulate ~1ms work
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    auto stats = profiler.getStats("scoped_test");
    REQUIRE(stats.sampleCount == 1);
    REQUIRE(stats.avg >= 0.5); // At least 0.5ms (sleep + overhead)
    REQUIRE(stats.avg < 50.0); // Sanity upper bound
}

TEST_CASE("LatencyProfiler: reset clears all data", "[latency][benchmark]")
{
    LatencyProfiler profiler;
    profiler.record(1, 5.0, "test");

    auto stats = profiler.getStats("test");
    REQUIRE(stats.sampleCount == 1);

    profiler.reset();

    auto afterReset = profiler.getStats("test");
    REQUIRE(afterReset.sampleCount == 0);
}

TEST_CASE("LatencyProfiler: alert callback on overshoot", "[latency][benchmark]")
{
    LatencyProfiler profiler;
    profiler.setThresholdMs(5.0);

    int alertCount = 0;
    profiler.setAlertCallback([&alertCount](uint64_t, double, const std::string &)
                              { ++alertCount; });

    profiler.record(1, 3.0, "test"); // Under
    profiler.record(2, 7.0, "test"); // Over → alert
    profiler.record(3, 2.0, "test"); // Under
    profiler.record(4, 9.0, "test"); // Over → alert

    REQUIRE(alertCount == 2);
}

// ============================================================================
// Baseline Latency Benchmarks
// ============================================================================

TEST_CASE("Benchmark: ChordDetector single detection < 1ms", "[latency][benchmark]")
{
    using Clock = std::chrono::high_resolution_clock;
    ChordDetector detector;

    PitchClassSet pcs;
    pcs.set(PitchClass::C);
    pcs.set(PitchClass::E);
    pcs.set(PitchClass::G);

    constexpr int WARMUP = 100;
    constexpr int ITERATIONS = 5000;

    // Warmup
    for (int i = 0; i < WARMUP; ++i)
    {
        auto r = detector.detect(pcs, PitchClass::C);
        (void)r;
    }

    // Timed run
    auto start = Clock::now();
    for (int i = 0; i < ITERATIONS; ++i)
    {
        auto r = detector.detect(pcs, PitchClass::C);
        (void)r;
    }
    auto end = Clock::now();

    double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
    double avgMs = totalMs / ITERATIONS;

    INFO("ChordDetector avg latency: " << avgMs << " ms over " << ITERATIONS << " iterations");
    REQUIRE(avgMs < 1.0);
}

TEST_CASE("Benchmark: TemporalBuffer update + query < 0.5ms", "[latency][benchmark]")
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

    constexpr int ITERATIONS = 5000;

    auto start = Clock::now();
    for (int i = 0; i < ITERATIONS; ++i)
    {
        chord.timestamp = static_cast<double>(i) * 0.001;
        buffer.update(chord);
        auto stable = buffer.getStableChord();
        (void)stable;
    }
    auto end = Clock::now();

    double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
    double avgMs = totalMs / ITERATIONS;

    INFO("TemporalBuffer avg latency: " << avgMs << " ms over " << ITERATIONS << " iterations");
    REQUIRE(avgMs < 0.5);
}

TEST_CASE("Benchmark: Full pipeline (detect + buffer) < 5ms", "[latency][benchmark]")
{
    using Clock = std::chrono::high_resolution_clock;
    ChordDetector detector;

    TemporalBufferConfig config;
    config.windowSizeMs = 200.0;
    config.lookAheadMs = 50.0;
    config.stabilityThreshold = 0.5f;
    config.minConsensusCount = 2;
    TemporalBuffer buffer(config);

    PitchClassSet pcs;
    pcs.set(PitchClass::C);
    pcs.set(PitchClass::E);
    pcs.set(PitchClass::G);
    pcs.set(PitchClass::B);

    constexpr int ITERATIONS = 1000;
    LatencyProfiler profiler;
    profiler.setThresholdMs(5.0);

    for (int i = 0; i < ITERATIONS; ++i)
    {
        auto start = Clock::now();

        // Detect
        Chord detected = detector.detect(pcs, PitchClass::C);
        detected.timestamp = static_cast<double>(i) * 0.01;

        // Buffer
        buffer.update(detected);
        auto stable = buffer.getStableChord();
        (void)stable;

        auto end = Clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        profiler.record(static_cast<uint64_t>(i), ms, "pipeline");
    }

    auto stats = profiler.getStats("pipeline");
    INFO("Pipeline avg: " << stats.avg << " ms, p95: " << stats.p95
                          << " ms, p99: " << stats.p99 << " ms, max: " << stats.max << " ms");
    INFO("Pass rate (< 5ms): " << stats.passRate() << "%");

    REQUIRE(stats.avg < 5.0);
    REQUIRE(stats.p95 < 5.0);
    REQUIRE(stats.passRate() >= 99.0);
}

TEST_CASE("Benchmark: UIMessageQueue throughput", "[latency][benchmark]")
{
    using Clock = std::chrono::high_resolution_clock;
    UIMessageQueue queue(4096);

    constexpr int ITERATIONS = 10000;

    // Push throughput
    auto start = Clock::now();
    for (int i = 0; i < ITERATIONS; ++i)
    {
        UIChordUpdate cu;
        cu.chordName = "C Major";
        cu.confidence = 0.95;
        queue.push(cu);
    }
    auto pushEnd = Clock::now();

    // Pop throughput
    UIMessage msg;
    int popped = 0;
    auto popStart = Clock::now();
    while (queue.tryPop(msg))
    {
        ++popped;
    }
    auto popEnd = Clock::now();

    double pushMs = std::chrono::duration<double, std::milli>(pushEnd - start).count();
    double popMs = std::chrono::duration<double, std::milli>(popEnd - popStart).count();

    INFO("Push " << ITERATIONS << " messages: " << pushMs << " ms ("
                 << (pushMs / ITERATIONS * 1000.0) << " us/msg)");
    INFO("Pop " << popped << " messages: " << popMs << " ms ("
                << (popMs / popped * 1000.0) << " us/msg)");

    // Each push/pop should be sub-microsecond on average
    REQUIRE(pushMs / ITERATIONS < 0.1); // < 100us per push
    REQUIRE(popMs / popped < 0.1);      // < 100us per pop
}

TEST_CASE("Benchmark: LatencyProfiler recording overhead < 0.01ms", "[latency][benchmark]")
{
    using Clock = std::chrono::high_resolution_clock;
    LatencyProfiler profiler;

    constexpr int ITERATIONS = 10000;

    auto start = Clock::now();
    for (int i = 0; i < ITERATIONS; ++i)
    {
        profiler.record(static_cast<uint64_t>(i), static_cast<double>(i) * 0.001, "bench");
    }
    auto end = Clock::now();

    double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
    double avgMs = totalMs / ITERATIONS;

    INFO("LatencyProfiler record avg: " << avgMs << " ms");
    REQUIRE(avgMs < 0.01); // Recording itself should be near-zero overhead
}
