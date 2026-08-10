#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Splitter.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using lumina::core::EventRouter;
using lumina::widgets::Splitter;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

// --- ratioForPosition(): the drag-to-ratio math --------------------------
TEST_CASE("Splitter: a position at the exact midpoint of the container gives ratio 0.5",
          "[widgets][splitter]") {
    const double value = Splitter::ratioForPosition(250.0, 500.0f, 0.1, 0.9);
    CHECK(value == Approx(0.5));
}

TEST_CASE("Splitter: a position 60% into the container gives ratio 0.6", "[widgets][splitter]") {
    const double value = Splitter::ratioForPosition(300.0, 500.0f, 0.1, 0.9);
    CHECK(value == Approx(0.6));
}

TEST_CASE("Splitter: the result is clamped into [minRatio, maxRatio]", "[widgets][splitter]") {
    const double tooFar = Splitter::ratioForPosition(10000.0, 500.0f, 0.1, 0.9);
    CHECK(tooFar == Approx(0.9));

    const double tooClose = Splitter::ratioForPosition(-10000.0, 500.0f, 0.1, 0.9);
    CHECK(tooClose == Approx(0.1));
}

TEST_CASE("Splitter: calling ratioForPosition() twice with the same position gives the same "
          "ratio -- idempotent, not incremental",
          "[widgets][splitter]") {
    // The whole point of measuring against the outer container instead
    // of the handle: unlike an increment-on-current-ratio formula, this
    // needs no prior state, so repeated calls for the same underlying
    // pointer position never double-count.
    const double first = Splitter::ratioForPosition(300.0, 500.0f, 0.1, 0.9);
    const double second = Splitter::ratioForPosition(300.0, 500.0f, 0.1, 0.9);
    CHECK(first == Approx(second));
}

TEST_CASE("Splitter: a degenerate (zero-size) container clamps to the range's own midpoint "
          "without dividing by zero",
          "[widgets][splitter]") {
    const double value = Splitter::ratioForPosition(100.0, 0.0f, 0.1, 0.9);
    CHECK(value == Approx(0.5));
}

// --- build(): structure ---------------------------------------------------
TEST_CASE("Splitter: build() carries its own id and both panes' content", "[widgets][splitter]") {
    Splitter splitter("main-split", 0.5, 400.0f, 200.0f);
    splitter.setFirstPane(lumina::core::VNode("left", "<div id=\"left\">Left</div>"));
    splitter.setSecondPane(lumina::core::VNode("right", "<div id=\"right\">Right</div>"));
    auto node = splitter.build();
    CHECK(node.getId() == "main-split");
    const std::string& html = node.getOutput();
    CHECK(html.find("id=\"main-split\"") != std::string::npos);
    CHECK(html.find(">Left</div>") != std::string::npos);
    CHECK(html.find(">Right</div>") != std::string::npos);
}

TEST_CASE("Splitter: the handle carries the drag marker and reports to the splitter's own id",
          "[widgets][splitter]") {
    Splitter splitter("main-split", 0.5, 400.0f, 200.0f);
    const std::string html = splitter.build().getOutput();
    CHECK(html.find("id=\"main-split-handle\"") != std::string::npos);
    CHECK(html.find("data-lumina-drag=\"1\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"main-split\"") != std::string::npos);
}

TEST_CASE("Splitter: the handle measures against the outer splitter, not itself",
          "[widgets][splitter]") {
    // See Splitter.h's own top comment: the handle's own position shifts
    // every render, so it names the *outer* (fixed-size) container as
    // its own drag reference frame instead of defaulting to itself.
    Splitter splitter("main-split", 0.5, 400.0f, 200.0f);
    const std::string html = splitter.build().getOutput();
    CHECK(html.find("data-lumina-drag-relative-to=\"main-split\"") != std::string::npos);
}

TEST_CASE("Splitter: a pane wrapper's own changed width is patchable -- setOwnStyle() opts a "
          "container node into it",
          "[widgets][splitter]") {
    // Real bug this shipped with once: a pane wrapper has a child (see
    // build()'s own addChild()), which makes it a *container* to the
    // diff engine -- a container's own inline style is only ever
    // revisited on a later render if it explicitly opted in via
    // setOwnStyle(). Without that call, `ratio` updated correctly
    // server-side but neither pane ever visually resized. Asserting on
    // the VNode's own recorded style (not just the rendered HTML, which
    // would pass even without the fix) is what actually catches a
    // regression back to the old, silently-broken behavior.
    Splitter splitter("s", 0.25, 400.0f, 200.0f);
    auto node = splitter.build();
    const auto& firstWrapper = node.getChildren().at(0);
    CHECK(!firstWrapper.getOwnStyle().empty());
    CHECK(firstWrapper.getOwnStyle().find("width:100px") != std::string::npos);
}

TEST_CASE("Splitter: Horizontal orientation lays panes out in a row with a col-resize cursor",
          "[widgets][splitter]") {
    Splitter splitter("s", 0.5, 400.0f, 200.0f, Splitter::Orientation::Horizontal);
    const std::string html = splitter.build().getOutput();
    CHECK(html.find("flex-direction:row;") != std::string::npos);
    CHECK(html.find("cursor:col-resize;") != std::string::npos);
}

TEST_CASE("Splitter: Vertical orientation lays panes out in a column with a row-resize cursor",
          "[widgets][splitter]") {
    Splitter splitter("s", 0.5, 400.0f, 200.0f, Splitter::Orientation::Vertical);
    const std::string html = splitter.build().getOutput();
    CHECK(html.find("flex-direction:column;") != std::string::npos);
    CHECK(html.find("cursor:row-resize;") != std::string::npos);
}

TEST_CASE("Splitter: a ratio outside [minRatio, maxRatio] renders clamped, not left to overflow",
          "[widgets][splitter]") {
    // 400px wide, ratio 1.5 (nonsensical) should render as if it were
    // maxRatio (0.9 by default) -- the first pane at 360px, not 600px.
    Splitter splitter("s", 1.5, 400.0f, 200.0f);
    const std::string html = splitter.build().getOutput();
    CHECK(html.find("width:360px;") != std::string::npos);
    CHECK(html.find("width:600px;") == std::string::npos);
}

// --- dragstart/drag/dragend -----------------------------------------------
TEST_CASE("Splitter: onDragStart()/onDrag()/onDragEnd() each register their own event on this splitter's id",
          "[widgets][splitter][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string started, dragged, ended;
    Splitter splitter("s", 0.5, 400.0f, 200.0f);
    splitter.onDragStart([&](const std::string& v) { started = v; });
    splitter.onDrag([&](const std::string& v) { dragged = v; });
    splitter.onDragEnd([&](const std::string& v) { ended = v; });

    scoped.router.dispatch("s", "dragstart", "12,34");
    scoped.router.dispatch("s", "drag", "150,20");
    scoped.router.dispatch("s", "dragend", "180,20");

    CHECK(started == "12,34");
    CHECK(dragged == "150,20");
    CHECK(ended == "180,20");
}
