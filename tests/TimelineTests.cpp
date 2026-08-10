#include "lumina/widgets/Timeline.h"

#include <catch2/catch_test_macros.hpp>

using lumina::widgets::Timeline;

TEST_CASE("Timeline: addEntry() grows size() and appears in output", "[widgets][timeline]") {
    Timeline timeline("tl");
    CHECK(timeline.size() == 0);
    timeline.addEntry({.id = "e1", .title = "Deployed", .timestamp = "2 min ago"});
    CHECK(timeline.size() == 1);

    const std::string html = timeline.build().getOutput();
    CHECK(html.find("Deployed") != std::string::npos);
    CHECK(html.find("2 min ago") != std::string::npos);
}

TEST_CASE("Timeline: an empty description is omitted from the output", "[widgets][timeline]") {
    Timeline timeline("tl");
    timeline.addEntry({.id = "e1", .title = "Deployed", .timestamp = "now", .description = ""});

    auto node = timeline.build();
    REQUIRE(node.getChildren().size() == 1);
    // The description div's own distinguishing style is absent entirely
    // -- not rendered as an empty <div></div>, just skipped.
    CHECK(node.getChildren()[0].getOutput().find("opacity:0.85") == std::string::npos);
}

TEST_CASE("Timeline: a non-empty description is included", "[widgets][timeline]") {
    Timeline timeline("tl");
    timeline.addEntry({.id = "e1", .title = "Deployed", .timestamp = "now", .description = "Version 2.3.0 shipped"});

    const std::string html = timeline.build().getOutput();
    CHECK(html.find("Version 2.3.0 shipped") != std::string::npos);
}

TEST_CASE("Timeline: only the last entry omits the connector line", "[widgets][timeline]") {
    Timeline timeline("tl");
    timeline.addEntry({.id = "e1", .title = "First", .timestamp = "t1"});
    timeline.addEntry({.id = "e2", .title = "Second", .timestamp = "t2"});

    auto node = timeline.build();
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getOutput().find("border-left") != std::string::npos);
    CHECK(node.getChildren()[1].getOutput().find("border-left") == std::string::npos);
}

TEST_CASE("Timeline: each entry is a real child VNode keyed by its own id", "[widgets][timeline]") {
    Timeline timeline("tl");
    timeline.addEntry({.id = "e1", .title = "First", .timestamp = "t1"});
    timeline.addEntry({.id = "e2", .title = "Second", .timestamp = "t2"});

    auto node = timeline.build();
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "tl-entry-e1");
    CHECK(node.getChildren()[1].getId() == "tl-entry-e2");
}

TEST_CASE("Timeline: title and description are HTML-escaped", "[widgets][timeline]") {
    Timeline timeline("tl");
    timeline.addEntry({.id = "e1", .title = "<script>alert(1)</script>", .timestamp = "now"});

    const std::string html = timeline.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("Timeline: build() carries the timeline's own id", "[widgets][timeline]") {
    Timeline timeline("my-timeline");
    auto node = timeline.build();
    CHECK(node.getId() == "my-timeline");
}
