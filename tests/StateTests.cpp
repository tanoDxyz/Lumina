#include "lumina/core/State.h"

#include <catch2/catch_test_macros.hpp>

#include <thread>
#include <vector>

using lumina::core::State;

TEST_CASE("State: get() returns the initial value", "[state]") {
    State<int> s(42);
    CHECK(s.get() == 42);
}

TEST_CASE("State: default-constructed value when no initial value given", "[state]") {
    State<int> s;
    CHECK(s.get() == 0);
}

TEST_CASE("State: set() updates the value", "[state]") {
    State<int> s(1);
    s.set(2);
    CHECK(s.get() == 2);
}

TEST_CASE("State: set() notifies subscribers with the new value", "[state]") {
    State<int> s(0);
    int received = -1;
    s.subscribe([&](int v) { received = v; });
    s.set(5);
    CHECK(received == 5);
}

TEST_CASE("State: subscribe() does not retroactively call with the current value", "[state]") {
    State<int> s(99);
    bool called = false;
    s.subscribe([&](int) { called = true; });
    CHECK_FALSE(called);
}

TEST_CASE("State: multiple subscribers are all notified, in registration order", "[state]") {
    State<int> s(0);
    std::vector<int> order;
    s.subscribe([&](int) { order.push_back(1); });
    s.subscribe([&](int) { order.push_back(2); });
    s.subscribe([&](int) { order.push_back(3); });
    s.set(1);
    CHECK(order == std::vector<int>{1, 2, 3});
}

TEST_CASE("State: update() applies the mutator and notifies with the result", "[state]") {
    State<int> s(10);
    int received = -1;
    s.subscribe([&](int v) { received = v; });
    s.update([](int v) { return v + 1; });
    CHECK(s.get() == 11);
    CHECK(received == 11);
}

TEST_CASE("State: set() with an unchanged value skips notification for equality-comparable T", "[state]") {
    State<int> s(5);
    int notifyCount = 0;
    s.subscribe([&](int) { notifyCount++; });

    s.set(5); // same value -- must not notify
    CHECK(notifyCount == 0);

    s.set(6); // genuine change -- must notify
    CHECK(notifyCount == 1);

    s.set(6); // same again -- must not notify
    CHECK(notifyCount == 1);
}

TEST_CASE("State: the demo's exact 'remove from empty list' no-op is skipped", "[state]") {
    // Regression test for the concrete bug this behavior fixes: clicking
    // "Remove Item" on an already-empty list used to trigger a full
    // re-render for a change that never actually happened.
    State<std::vector<int>> items(std::vector<int>{});
    int notifyCount = 0;
    items.subscribe([&](const std::vector<int>&) { notifyCount++; });

    items.update([](std::vector<int> v) {
        if (!v.empty()) v.pop_back();
        return v;
    });
    CHECK(notifyCount == 0);

    items.update([](std::vector<int> v) {
        v.push_back(1);
        return v;
    });
    CHECK(notifyCount == 1);
}

namespace {
    // Deliberately has no operator== -- exercises the fallback branch of
    // State<T>::set()'s `if constexpr`.
    struct NoEquality {
        int value = 0;
    };
} // namespace

TEST_CASE("State: concurrent update() calls don't lose increments", "[state]") {
    // Regression test for a real race: update() used to read the current
    // value and compute the new one under one lock, then call set() which
    // re-locked separately -- two concurrent update() calls could both
    // read the same stale value, compute the same "new" value, and the
    // second set() would then see no change and skip, silently losing an
    // increment. update() now does the whole read-compute-write in one
    // critical section, so every increment counts.
    State<int> counter(0);
    constexpr int threadCount = 8;
    constexpr int incrementsPerThread = 500;

    std::vector<std::thread> threads;
    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back([&counter] {
            for (int j = 0; j < incrementsPerThread; ++j) {
                counter.update([](int v) { return v + 1; });
            }
        });
    }
    for (auto& t : threads) t.join();

    CHECK(counter.get() == threadCount * incrementsPerThread);
}

TEST_CASE("State: a type without operator== always notifies (fallback, unchanged behavior)", "[state]") {
    State<NoEquality> s(NoEquality{5});
    int notifyCount = 0;
    s.subscribe([&](const NoEquality&) { notifyCount++; });

    s.set(NoEquality{5});
    s.set(NoEquality{5});
    s.set(NoEquality{5});

    CHECK(notifyCount == 3);
}
