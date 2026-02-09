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
        int val;
        REQUIRE_FALSE(q.tryPop(val));
        REQUIRE(q.sizeApprox() == 0);
    }

    SECTION("Single push/pop")
    {
        REQUIRE(q.tryPush(42));
        REQUIRE(q.sizeApprox() == 1);

        int val = 0;
        REQUIRE(q.tryPop(val));
        REQUIRE(val == 42);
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
            int val;
            REQUIRE(q.tryPop(val));
            REQUIRE(val == i);
        }
    }

    SECTION("Reset clears queue")
    {
        q.tryPush(1);
        q.tryPush(2);
        q.reset();
        REQUIRE(q.sizeApprox() == 0);
        int val;
        REQUIRE_FALSE(q.tryPop(val));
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
            int val;
            if (q.tryPop(val)) {
                received.push_back(val);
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

    NoteEvent result;
    REQUIRE(q.tryPop(result));
    REQUIRE(result.note == 60);
    REQUIRE(result.velocity == 100);
    REQUIRE(result.isNoteOn == true);
    REQUIRE(result.timestamp == 1.5);
}
