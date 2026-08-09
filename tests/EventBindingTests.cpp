#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Picker.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Button;
using lumina::widgets::Picker;

namespace {
    // EventBinding's "current router" is a single process-wide pointer
    // (see its own doc comment for why that's the right shape for
    // production use, unlike BuilderScope's real stack) -- fine for a
    // real Server, whose EventRouter lives for the whole process, but a
    // hazard here: Catch2 runs every TEST_CASE in one process, in
    // randomized order by default, and each test below constructs its
    // own short-lived EventRouter. Without cleanup, the global pointer
    // would keep pointing at a test's `router` after that test's scope
    // ends -- dangling, and live to be dereferenced by whichever
    // unrelated test the randomizer happens to run next (this is exactly
    // what happened before this guard existed: a SIGSEGV in a *different*
    // test than the one that actually set the router).
    //
    // Declared *after* `EventRouter router` in every test below, so C++'s
    // reverse-declaration-order destruction runs this guard's destructor
    // -- clearing the pointer -- before `router` itself is destroyed.
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Widget::on(): a no-op before any router is current", "[eventbinding]") {
    // No ScopedEventRouter here at all -- simulates a widget built in a
    // standalone context with no Server (e.g. WidgetSmokeTests.cpp
    // elsewhere in this suite). Explicitly cleared first regardless, so
    // this test's outcome doesn't depend on what ran before it.
    lumina::core::clearCurrentEventRouter();

    int calls = 0;
    Button("btn", "Go").onClick([&](const std::string&) { calls++; });

    // A fresh, unrelated router should have nothing registered on it --
    // the .onClick() call above had no current router to reach.
    EventRouter isolatedRouter;
    CHECK_FALSE(isolatedRouter.dispatch("btn", "click", ""));
    CHECK(calls == 0);
}

TEST_CASE("Button::onClick(): registers against this button's own id", "[eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    int calls = 0;
    std::string lastValue = "unset";
    Button("inc-btn", "Increment").onClick([&](const std::string& value) {
        calls++;
        lastValue = value;
    });

    const bool dispatched = scoped.router.dispatch("inc-btn", "click", "");
    CHECK(dispatched);
    CHECK(calls == 1);
    CHECK(lastValue.empty());
}

TEST_CASE("Widget::on(): a generic event name works, not just the convenience alias", "[eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    int calls = 0;
    std::string received;
    Picker("mode", {{"a", "A"}, {"b", "B"}}, "a").on("change", [&](const std::string& value) {
        calls++;
        received = value;
    });

    scoped.router.dispatch("mode", "change", "b");
    CHECK(calls == 1);
    CHECK(received == "b");
}

TEST_CASE("Widget::on(): re-registering the same id/event replaces, not duplicates", "[eventbinding]") {
    // Simulates what actually happens across renders: buildUi() runs
    // again, constructing a fresh Button("inc-btn", ...) and calling
    // .onClick() on it again -- the old handler must not also fire.
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    int firstHandlerCalls = 0;
    Button("inc-btn", "Increment").onClick([&](const std::string&) { firstHandlerCalls++; });

    int secondHandlerCalls = 0;
    Button("inc-btn", "Increment").onClick([&](const std::string&) { secondHandlerCalls++; });

    scoped.router.dispatch("inc-btn", "click", "");
    CHECK(firstHandlerCalls == 0);
    CHECK(secondHandlerCalls == 1);
}

TEST_CASE("Widget::on() is chainable alongside other fluent setters", "[eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    // Bare temporary, same shape as real usage inside a builder-DSL body
    // -- .setLabel() and .onClick() both return Button&, so the whole
    // chain operates on the one temporary before it's destroyed at `;`.
    int calls = 0;
    Button("btn", "original").setLabel("changed").onClick([&](const std::string&) { calls++; });

    scoped.router.dispatch("btn", "click", "");
    CHECK(calls == 1);
}
