#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Knob.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using lumina::core::EventRouter;
using lumina::widgets::Knob;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Knob: build() carries the knob's own id, an <svg>, and the drag marker", "[widgets][knob]") {
    Knob knob("volume-knob", 50.0);
    auto node = knob.build();
    CHECK(node.getId() == "volume-knob");
    const std::string& html = node.getOutput();
    CHECK(html.find("<svg id=\"volume-knob\"") != std::string::npos);
    CHECK(html.find("data-lumina-drag=\"1\"") != std::string::npos);
    CHECK(html.find("</svg>") != std::string::npos);
}

TEST_CASE("Knob: setValue()/getValue() round-trip", "[widgets][knob]") {
    Knob knob("k", 10.0, 0.0, 100.0);
    knob.setValue(77.0);
    CHECK(knob.getValue() == 77.0);
}

// --- valueForPointerPosition(): the drag-to-value angle math ------------
// A 100x100 knob, center at (50, 50) -- picking cardinal directions keeps
// the expected clock angle (and therefore fraction) obvious by hand: top
// is the sweep's own midpoint (noon = halfway between min and max, the
// same "straight up is the middle" intuition a real volume knob has),
// right is 3/4 of the way to max, left is 1/4 of the way from min.
TEST_CASE("Knob: pointer straight up from center maps to the sweep's midpoint", "[widgets][knob]") {
    const double value = Knob::valueForPointerPosition(50.0, 0.0, 100.0, 100.0, 0.0, 100.0);
    CHECK(value == Approx(50.0).margin(0.01));
}

TEST_CASE("Knob: pointer straight right from center maps to 5/6 of the range", "[widgets][knob]") {
    // clockDeg = 90 -> fraction = (90 - (-135)) / 270 = 225/270 = 0.8333...
    const double value = Knob::valueForPointerPosition(100.0, 50.0, 100.0, 100.0, 0.0, 100.0);
    CHECK(value == Approx(83.333).margin(0.01));
}

TEST_CASE("Knob: pointer straight left from center maps to 1/6 of the range", "[widgets][knob]") {
    // clockDeg = -90 -> fraction = (-90 - (-135)) / 270 = 45/270 = 0.1666...
    const double value = Knob::valueForPointerPosition(0.0, 50.0, 100.0, 100.0, 0.0, 100.0);
    CHECK(value == Approx(16.667).margin(0.01));
}

TEST_CASE("Knob: a drag past the dead zone clamps to max, not a wraparound to min", "[widgets][knob]") {
    // clockDeg ~150 (past +135) -- bottom-right, beyond the draggable
    // range's own end.
    const double value = Knob::valueForPointerPosition(75.0, 93.3, 100.0, 100.0, 0.0, 100.0);
    CHECK(value == Approx(100.0).margin(0.01));
}

TEST_CASE("Knob: a drag past the dead zone the other way clamps to min", "[widgets][knob]") {
    // clockDeg ~-150 (past -135) -- bottom-left, beyond the draggable
    // range's own start.
    const double value = Knob::valueForPointerPosition(25.0, 93.3, 100.0, 100.0, 0.0, 100.0);
    CHECK(value == Approx(0.0).margin(0.01));
}

TEST_CASE("Knob: valueForPointerPosition honors a non-default [min, max]", "[widgets][knob]") {
    const double value = Knob::valueForPointerPosition(50.0, 0.0, 100.0, 100.0, -10.0, 10.0);
    CHECK(value == Approx(0.0).margin(0.01)); // straight up -> the range's own midpoint
}

// --- dragstart/drag/dragend: three distinct events on one target id -----
TEST_CASE("Knob: onDrag()/onDragStart()/onDragEnd() each register their own event on this knob's id",
          "[widgets][knob][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string started, dragged, ended;
    Knob knob("k", 50.0);
    knob.onDragStart([&](const std::string& v) { started = v; });
    knob.onDrag([&](const std::string& v) { dragged = v; });
    knob.onDragEnd([&](const std::string& v) { ended = v; });

    // Knob never parses "x,y" itself -- see this class's own top comment
    // -- so the raw payload should reach the handler untouched.
    scoped.router.dispatch("k", "dragstart", "12,34");
    scoped.router.dispatch("k", "drag", "40,41");
    scoped.router.dispatch("k", "dragend", "70,71");

    CHECK(started == "12,34");
    CHECK(dragged == "40,41");
    CHECK(ended == "70,71");
}
