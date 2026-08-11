#include "lumina/core/EventRouter.h"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using lumina::core::EventRouter;

TEST_CASE("EventRouter: dispatch() invokes the registered handler with the reported value", "[eventrouter]") {
    EventRouter router;
    std::string received;
    router.on("btn", "click", [&](const std::string& value) { received = value; });

    CHECK(router.dispatch("btn", "click", "hello"));
    CHECK(received == "hello");
}

TEST_CASE("EventRouter: dispatch() returns false for an unregistered target/event", "[eventrouter]") {
    EventRouter router;
    CHECK_FALSE(router.dispatch("nothing", "click", ""));
}

TEST_CASE("EventRouter: dispatch() returns true and does not propagate when the handler throws std::exception",
          "[eventrouter]") {
    // Regression test: a handler throwing used to crash the whole process,
    // since dispatch() had no try/catch around the invocation and this
    // runs from a uWS callback that can't tolerate an escaping exception.
    EventRouter router;
    router.on("btn", "click", [](const std::string&) { throw std::runtime_error("boom"); });

    bool dispatched = false;
    CHECK_NOTHROW(dispatched = router.dispatch("btn", "click", ""));
    CHECK(dispatched);
}

TEST_CASE("EventRouter: dispatch() does not propagate a non-std::exception throw either", "[eventrouter]") {
    EventRouter router;
    router.on("btn", "click", [](const std::string&) { throw 42; });

    CHECK_NOTHROW(router.dispatch("btn", "click", ""));
}

TEST_CASE("EventRouter: a throwing handler doesn't stop a later dispatch() to the same target", "[eventrouter]") {
    EventRouter router;
    int successfulCalls = 0;
    router.on("btn", "click", [&](const std::string&) {
        ++successfulCalls;
        throw std::runtime_error("boom");
    });

    router.dispatch("btn", "click", "");
    router.dispatch("btn", "click", "");
    CHECK(successfulCalls == 2);
}

TEST_CASE("EventRouter: a handler that re-registers itself mid-dispatch completes safely", "[eventrouter]") {
    // Regression test for the "cheap to just redo on every render"
    // registration model: a handler commonly triggers a re-render that
    // re-registers a fresh handler for the exact same (target, event)
    // before the original call returns. dispatch() copies the handler out
    // before invoking it specifically so this can't reassign the
    // std::function that's still executing out from under itself.
    EventRouter router;
    int firstHandlerCalls = 0;
    int secondHandlerCalls = 0;

    router.on("btn", "click", [&](const std::string&) {
        ++firstHandlerCalls;
        router.on("btn", "click", [&](const std::string&) { ++secondHandlerCalls; });
    });

    CHECK_NOTHROW(router.dispatch("btn", "click", ""));
    CHECK(firstHandlerCalls == 1);
    CHECK(secondHandlerCalls == 0);

    router.dispatch("btn", "click", "");
    CHECK(firstHandlerCalls == 1);
    CHECK(secondHandlerCalls == 1);
}

TEST_CASE("EventRouter: registering the same target/event again replaces the previous handler", "[eventrouter]") {
    EventRouter router;
    int firstCalls = 0;
    int secondCalls = 0;
    router.on("btn", "click", [&](const std::string&) { ++firstCalls; });
    router.on("btn", "click", [&](const std::string&) { ++secondCalls; });

    router.dispatch("btn", "click", "");
    CHECK(firstCalls == 0);
    CHECK(secondCalls == 1);
}
