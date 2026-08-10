#include "lumina/core/EventBinding.h"
#include "lumina/widgets/LogPanel.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::LogPanel;

namespace {
    // Same idiom EventBindingTests.cpp's own ScopedEventRouter uses --
    // see its doc comment there for why the cleanup matters (Catch2 runs
    // every TEST_CASE in one process, in randomized order, and
    // EventBinding's "current router" is a single process-wide pointer).
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("LogPanel: push() grows up to capacity, then evicts the oldest line", "[widgets][logpanel]") {
    LogPanel log("app-log", /*capacity=*/3, 18.0f, 90.0f);
    log.push("line0");
    log.push("line1");
    log.push("line2");
    CHECK(log.size() == 3);
    CHECK(log.capacity() == 3);

    log.push("line3");
    CHECK(log.size() == 3);

    const std::string html = log.build().getOutput();
    CHECK(html.find(">line0<") == std::string::npos);
    CHECK(html.find(">line1<") != std::string::npos);
    CHECK(html.find(">line2<") != std::string::npos);
    CHECK(html.find(">line3<") != std::string::npos);
}

TEST_CASE("LogPanel: capacity 0 is clamped to at least 1", "[widgets][logpanel]") {
    LogPanel log("l", /*capacity=*/0, 18.0f, 90.0f);
    CHECK(log.capacity() == 1);
    log.push("a");
    log.push("b");
    CHECK(log.size() == 1);
}

TEST_CASE("LogPanel: sticks to the bottom by default as lines arrive", "[widgets][logpanel]") {
    // 90px viewport / 18px rows = 5 visible rows. With only 3 lines the
    // content doesn't overflow the viewport yet, so max scroll is 0.
    LogPanel log("l", 100, 18.0f, 90.0f);
    CHECK(log.isStickingToBottom());
    log.push("a");
    log.push("b");
    log.push("c");
    CHECK(log.isStickingToBottom());
}

TEST_CASE("LogPanel: reportScroll() away from the bottom pauses auto-scroll", "[widgets][logpanel]") {
    LogPanel log("l", 100, 18.0f, 90.0f);
    for (int i = 0; i < 20; ++i) log.push("line" + std::to_string(i));
    REQUIRE(log.isStickingToBottom());

    // Scroll to the very top -- far from the bottom.
    log.reportScroll(0.0f);
    CHECK_FALSE(log.isStickingToBottom());
}

TEST_CASE("LogPanel: reportScroll() back near the bottom resumes auto-scroll", "[widgets][logpanel]") {
    LogPanel log("l", 100, 18.0f, 90.0f);
    for (int i = 0; i < 20; ++i) log.push("line" + std::to_string(i));
    log.reportScroll(0.0f);
    REQUIRE_FALSE(log.isStickingToBottom());

    // 20 lines * 18px - 90px viewport = 270px max scroll.
    log.reportScroll(270.0f);
    CHECK(log.isStickingToBottom());
}

TEST_CASE("LogPanel: a paused reader's scroll position is left untouched by new pushes",
          "[widgets][logpanel]") {
    LogPanel log("l", 100, 18.0f, 90.0f);
    for (int i = 0; i < 20; ++i) log.push("line" + std::to_string(i));
    log.reportScroll(36.0f); // scrolled up, away from the bottom
    REQUIRE_FALSE(log.isStickingToBottom());

    log.push("line20");
    log.push("line21");

    // Still visible near the top of the (now-larger) window -- proves
    // the paused scroll position wasn't silently reset to the bottom.
    const std::string html = log.build().getOutput();
    CHECK(html.find(">line0<") != std::string::npos);
}

TEST_CASE("LogPanel: Warn/Error lines get a bracketed prefix and a colored row", "[widgets][logpanel]") {
    LogPanel log("l", 10, 18.0f, 90.0f);
    log.push("disk ok", LogPanel::Level::Info);
    log.push("disk filling up", LogPanel::Level::Warn);
    log.push("disk full", LogPanel::Level::Error);

    const std::string html = log.build().getOutput();
    CHECK(html.find(">disk ok<") != std::string::npos);
    CHECK(html.find("[WARN] disk filling up") != std::string::npos);
    CHECK(html.find("[ERROR] disk full") != std::string::npos);
    CHECK(html.find("color:") != std::string::npos);
}

TEST_CASE("LogPanel: log text is HTML-escaped", "[widgets][logpanel]") {
    LogPanel log("l", 10, 18.0f, 90.0f);
    log.push("<script>alert(1)</script>");
    const std::string html = log.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("LogPanel: build() carries the panel's own id", "[widgets][logpanel]") {
    LogPanel log("app-log", 10, 18.0f, 90.0f);
    CHECK(log.id() == "app-log");
    auto node = log.build();
    CHECK(node.getId() == "app-log");
    CHECK(node.getOutput().find("id=\"app-log\"") != std::string::npos);
}

TEST_CASE("LogPanel: build() self-registers scroll handling, no app-side wiring needed",
          "[widgets][logpanel][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    LogPanel log("app-log", 100, 18.0f, 90.0f);
    for (int i = 0; i < 20; ++i) log.push("line" + std::to_string(i));

    // build() is what registers the handler -- nothing is wired until
    // this runs, mirroring how it's only ever called from inside a real
    // render in application code.
    log.build();
    REQUIRE(log.isStickingToBottom());

    const bool dispatched = scoped.router.dispatch("app-log", "scroll", "0");
    CHECK(dispatched);
    CHECK_FALSE(log.isStickingToBottom());
}

TEST_CASE("LogPanel: re-registers on every build() call without accumulating handlers",
          "[widgets][logpanel][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    LogPanel log("app-log", 100, 18.0f, 90.0f);
    for (int i = 0; i < 20; ++i) log.push("line" + std::to_string(i));

    log.build();
    log.build();
    log.build();

    // A malformed value from a fresh dispatch shouldn't leave stale
    // state behind from an earlier registration -- only one handler
    // should ever be live for this (id, event) pair (see
    // EventRouter::on()'s own "replaces, not duplicates" doc comment).
    scoped.router.dispatch("app-log", "scroll", "not-a-number");
    CHECK(log.isStickingToBottom()); // unchanged: the bad value was ignored

    scoped.router.dispatch("app-log", "scroll", "0");
    CHECK_FALSE(log.isStickingToBottom());
}
