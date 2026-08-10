#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Stepper.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Stepper;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };

    std::vector<Stepper::Step> threeSteps() {
        return {{"a", "Account"}, {"b", "Shipping"}, {"c", "Payment"}};
    }
} // namespace

TEST_CASE("Stepper: steps before the current one are Done", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    CHECK(stepper.stateOf("a") == Stepper::State::Done);
}

TEST_CASE("Stepper: the current step is Current", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    CHECK(stepper.stateOf("b") == Stepper::State::Current);
}

TEST_CASE("Stepper: steps after the current one are Upcoming", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    CHECK(stepper.stateOf("c") == Stepper::State::Upcoming);
}

TEST_CASE("Stepper: an unknown step id is Upcoming", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    CHECK(stepper.stateOf("does-not-exist") == Stepper::State::Upcoming);
}

TEST_CASE("Stepper: an unknown currentStepId leaves every step Upcoming", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "does-not-exist");
    CHECK(stepper.stateOf("a") == Stepper::State::Upcoming);
    CHECK(stepper.stateOf("c") == Stepper::State::Upcoming);
}

TEST_CASE("Stepper: the first step is Current when it's also currentStepId", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "a");
    CHECK(stepper.stateOf("a") == Stepper::State::Current);
    CHECK(stepper.stateOf("b") == Stepper::State::Upcoming);
}

TEST_CASE("Stepper: Done steps render as clickable buttons targeting the stepper's own id",
          "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    const std::string html = stepper.build().getOutput();
    CHECK(html.find("value=\"a\" data-lumina-event=\"click\" data-lumina-target=\"s\"") != std::string::npos);
}

TEST_CASE("Stepper: Current/Upcoming steps are not clickable buttons", "[widgets][stepper]") {
    Stepper stepper("s", threeSteps(), "b");
    const std::string html = stepper.build().getOutput();
    CHECK(html.find("value=\"b\"") == std::string::npos);
    CHECK(html.find("value=\"c\"") == std::string::npos);
}

TEST_CASE("Stepper: onClick fires with the clicked step's id", "[widgets][stepper][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string clicked;
    Stepper("s", threeSteps(), "b").onClick([&](const std::string& v) { clicked = v; });

    scoped.router.dispatch("s", "click", "a");
    CHECK(clicked == "a");
}

TEST_CASE("Stepper: step labels are HTML-escaped", "[widgets][stepper]") {
    Stepper stepper("s", {{"a", "<script>alert(1)</script>"}}, "a");
    const std::string html = stepper.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("Stepper: build() carries the stepper's own id", "[widgets][stepper]") {
    Stepper stepper("my-stepper", threeSteps(), "a");
    auto node = stepper.build();
    CHECK(node.getId() == "my-stepper");
}
