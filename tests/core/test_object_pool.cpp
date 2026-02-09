// ============================================================================
// SAMVAD — Object Pool Tests
// ============================================================================
#include <catch2/catch_test_macros.hpp>
#include "samvad/core/ObjectPool.h"
#include <string>
#include <vector>

using namespace samvad;

TEST_CASE("ObjectPool basic allocation", "[core][pool]")
{
    ObjectPool<int> pool(4);

    SECTION("Acquire and release")
    {
        int *obj = pool.acquire();
        REQUIRE(obj != nullptr);
        pool.release(obj);
    }

    SECTION("Exhaust pool")
    {
        std::vector<int *> objs;
        for (int i = 0; i < 4; ++i)
        {
            int *obj = pool.acquire();
            REQUIRE(obj != nullptr);
            objs.push_back(obj);
        }
        // Pool exhausted
        REQUIRE(pool.acquire() == nullptr);

        // Release one and reacquire
        pool.release(objs[0]);
        int *reacquired = pool.acquire();
        REQUIRE(reacquired != nullptr);
    }
}

TEST_CASE("ObjectPool RAII ScopedObject", "[core][pool]")
{
    ObjectPool<int> pool(4);

    SECTION("ScopedObject auto-releases")
    {
        {
            auto scoped = pool.acquireScoped();
            REQUIRE(scoped.get() != nullptr);
            *scoped = 42;
            REQUIRE(*scoped == 42);
        }
        // After scope exit, object is returned to pool
        int *obj = pool.acquire();
        REQUIRE(obj != nullptr);
    }
}

TEST_CASE("ObjectPool with complex types", "[core][pool]")
{
    ObjectPool<std::string> pool(2);

    auto scoped = pool.acquireScoped();
    REQUIRE(scoped.get() != nullptr);
    *scoped = "Hello SAMVAD";
    REQUIRE(*scoped == "Hello SAMVAD");
}
