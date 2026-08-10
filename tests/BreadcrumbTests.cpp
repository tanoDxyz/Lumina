#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Breadcrumb.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Breadcrumb;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Breadcrumb: build() carries the trail's own id", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs");
    auto node = trail.build();
    CHECK(node.getId() == "crumbs");
    CHECK(node.getOutput().find("id=\"crumbs\"") != std::string::npos);
}

TEST_CASE("Breadcrumb: every segment but the last is a clickable link", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs");
    trail.addSegment({.id = "home", .label = "Home"})
        .addSegment({.id = "docs", .label = "Docs"})
        .addSegment({.id = "widgets", .label = "Widgets"});

    const std::string html = trail.build().getOutput();
    CHECK(html.find("value=\"home\"") != std::string::npos);
    CHECK(html.find("value=\"docs\"") != std::string::npos);
    // The last segment is plain text, not a button carrying a value.
    CHECK(html.find("value=\"widgets\"") == std::string::npos);
    CHECK(html.find(">Widgets</span>") != std::string::npos);
}

TEST_CASE("Breadcrumb: links share one target -- this breadcrumb's own id", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs");
    trail.addSegment({.id = "home", .label = "Home"}).addSegment({.id = "docs", .label = "Docs"});
    const std::string html = trail.build().getOutput();
    CHECK(html.find("data-lumina-target=\"crumbs\"") != std::string::npos);
}

TEST_CASE("Breadcrumb: within maxVisible, nothing is collapsed", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs", 4);
    trail.addSegment({.id = "a", .label = "A"}).addSegment({.id = "b", .label = "B"});
    const std::string html = trail.build().getOutput();
    CHECK(html.find("&#8230;") == std::string::npos); // no ellipsis
    CHECK(html.find("value=\"a\"") != std::string::npos);
}

TEST_CASE("Breadcrumb: past maxVisible, the middle collapses to an ellipsis", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs", 3);
    trail.addSegment({.id = "a", .label = "A"})
        .addSegment({.id = "b", .label = "B"})
        .addSegment({.id = "c", .label = "C"})
        .addSegment({.id = "d", .label = "D"})
        .addSegment({.id = "e", .label = "E"});

    const std::string html = trail.build().getOutput();
    CHECK(html.find("&#8230;") != std::string::npos);
    // First segment survives...
    CHECK(html.find("value=\"a\"") != std::string::npos);
    // ...the tail (maxVisible - 1 = 2 segments closest to current) survives...
    CHECK(html.find("value=\"d\"") != std::string::npos);
    CHECK(html.find(">E</span>") != std::string::npos);
    // ...but the collapsed middle does not.
    CHECK(html.find("value=\"b\"") == std::string::npos);
    CHECK(html.find("value=\"c\"") == std::string::npos);
}

TEST_CASE("Breadcrumb: maxVisible is clamped to at least 2", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs", 0);
    trail.addSegment({.id = "a", .label = "A"})
        .addSegment({.id = "b", .label = "B"})
        .addSegment({.id = "c", .label = "C"});
    // maxVisible clamped to 2: first + ellipsis + last 1.
    const std::string html = trail.build().getOutput();
    CHECK(html.find("&#8230;") != std::string::npos);
    CHECK(html.find("value=\"a\"") != std::string::npos);
    CHECK(html.find(">C</span>") != std::string::npos);
    CHECK(html.find("value=\"b\"") == std::string::npos);
}

TEST_CASE("Breadcrumb: onClick() fires with the clicked segment's id", "[widgets][breadcrumb][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string clicked;
    Breadcrumb("crumbs").addSegment({.id = "home", .label = "Home"}).onClick(
        [&](const std::string& v) { clicked = v; });

    scoped.router.dispatch("crumbs", "click", "home");
    CHECK(clicked == "home");
}

TEST_CASE("Breadcrumb: labels are HTML-escaped", "[widgets][breadcrumb]") {
    Breadcrumb trail("crumbs");
    trail.addSegment({.id = "a", .label = "<script>alert(1)</script>"});
    const std::string html = trail.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}
