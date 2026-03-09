// ============================================================================
// SAMVAD — Lock-Free Queue Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/core/LockFreeQueue.h"
#include "samvad/common/MusicTypes.h"
#include <thread>
#include <vector>

using namespace samvad;

TEST_CASE("LockFreeQueue basic push/pop", "[core][queue]")
{
    LockFreeQueue<int, 16> q;

    SECTION("Empty queue")
    {
        REQUIRE_FALSE(q.tryPop().has_value());
        REQUIRE(q.sizeApprox() == 0);
    }

    SECTION("Single push/pop")
    {
        REQUIRE(q.tryPush(42));
        REQUIRE(q.sizeApprox() == 1);

        auto opt = q.tryPop();
        REQUIRE(opt.has_value());
        REQUIRE(*opt == 42);
        REQUIRE(q.sizeApprox() == 0);
    }

    SECTION("Fill to capacity")
    {
        // Capacity is 16, so we can push 15 items (one slot reserved)
        for (int i = 0; i < 15; ++i)
        {
            REQUIRE(q.tryPush(i));
        }
        // Queue should be full
        REQUIRE_FALSE(q.tryPush(99));
    }

    SECTION("FIFO order")
    {
        for (int i = 0; i < 10; ++i)
        {
            q.tryPush(i);
        }
        for (int i = 0; i < 10; ++i)
        {
            auto opt = q.tryPop();
            REQUIRE(opt.has_value());
            REQUIRE(*opt == i);
        }
    }

    SECTION("Reset clears queue")
    {
        q.tryPush(1);
        q.tryPush(2);
        q.reset();
        REQUIRE(q.sizeApprox() == 0);
        REQUIRE_FALSE(q.tryPop().has_value());
    }
}

TEST_CASE("LockFreeQueue concurrent SPSC", "[core][queue][threading]")
{
    LockFreeQueue<int, 1024> q;
    constexpr int NUM_ITEMS = 10000;

    std::vector<int> received;
    received.reserve(NUM_ITEMS);

    std::thread producer([&]
                         {
        for (int i = 0; i < NUM_ITEMS; ++i) {
            while (!q.tryPush(i)) {
                std::this_thread::yield();
            }
        } });

    std::thread consumer([&]
                         {
        int count = 0;
        while (count < NUM_ITEMS) {
            auto opt = q.tryPop();
            if (opt.has_value()) {
                received.push_back(*opt);
                ++count;
            } else {
                std::this_thread::yield();
            }
        } });

    producer.join();
    consumer.join();

    REQUIRE(received.size() == NUM_ITEMS);
    for (int i = 0; i < NUM_ITEMS; ++i)
    {
        REQUIRE(received[static_cast<size_t>(i)] == i);
    }
}

TEST_CASE("LockFreeQueue with NoteEvent", "[core][queue]")
{
    LockFreeQueue<NoteEvent, 64> q;

    NoteEvent event;
    event.note = 60;
    event.velocity = 100;
    event.isNoteOn = true;
    event.timestamp = 1.5;

    REQUIRE(q.tryPush(event));

    auto opt = q.tryPop();
    REQUIRE(opt.has_value());
    REQUIRE(opt->note == 60);
    REQUIRE(opt->velocity == 100);
    REQUIRE(opt->isNoteOn == true);
    REQUIRE(opt->timestamp == 1.5);
}
