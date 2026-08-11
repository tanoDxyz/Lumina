#include "lumina/core/EventBinding.h"
#include "lumina/widgets/TagInput.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::TagInput;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("TagInput: build() carries its own id and the draft field's live-input marker",
          "[widgets][taginput]") {
    TagInput field("skills", {}, "c+", "Add a skill...");
    const std::string html = field.build().getOutput();
    CHECK(html.find("id=\"skills\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"input\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"skills\"") != std::string::npos);
    CHECK(html.find("value=\"c+\"") != std::string::npos);
    CHECK(html.find("placeholder=\"Add a skill...\"") != std::string::npos);
}

TEST_CASE("TagInput: the draft field opts into the client-side clear-on-comma primitive",
          "[widgets][taginput]") {
    // See TagInput.h's own top comment: without this, a fast "word then
    // comma" burst can coalesce into a round trip the diff engine sees
    // as no change (empty draft in, empty draft out), leaving whatever
    // was physically typed stuck in the field.
    TagInput field("skills");
    const std::string html = field.build().getOutput();
    CHECK(html.find("data-lumina-clear-on=\",\"") != std::string::npos);
}

TEST_CASE("TagInput: an empty tag list renders the draft field with no pills", "[widgets][taginput]") {
    TagInput field("skills");
    const std::string html = field.build().getOutput();
    CHECK(html.find("lumina-chip") == std::string::npos);
}

TEST_CASE("TagInput: each tag renders its own pill with a remove button reporting that tag's own text",
          "[widgets][taginput]") {
    TagInput field("skills", {"C++", "Rust"});
    const std::string html = field.build().getOutput();
    CHECK(html.find(">C++") != std::string::npos);
    CHECK(html.find(">Rust") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"skills-remove\" value=\"C++\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"skills-remove\" value=\"Rust\"") != std::string::npos);
}

TEST_CASE("TagInput: setTags() replaces the pill list entirely on the next build()", "[widgets][taginput]") {
    TagInput field("skills", {"C++"});
    CHECK(field.build().getOutput().find(">C++") != std::string::npos);
    field.setTags({"Rust", "Go"});
    const std::string html = field.build().getOutput();
    CHECK(html.find(">C++") == std::string::npos);
    CHECK(html.find(">Rust") != std::string::npos);
    CHECK(html.find(">Go") != std::string::npos);
}

TEST_CASE("TagInput: setDraft() changes the field's own rendered value", "[widgets][taginput]") {
    TagInput field("skills");
    field.setDraft("Kotl");
    CHECK(field.build().getOutput().find("value=\"Kotl\"") != std::string::npos);
}

TEST_CASE("TagInput: onInput() fires with the draft field's live value, distinct from onRemoveTag()",
          "[widgets][taginput][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string typed, removed;
    TagInput field("skills", {"C++"});
    field.onInput([&](const std::string& v) { typed = v; });
    field.onRemoveTag([&](const std::string& v) { removed = v; });

    scoped.router.dispatch("skills", "input", "Ru");
    CHECK(typed == "Ru");
    CHECK(removed.empty());

    scoped.router.dispatch("skills-remove", "click", "C++");
    CHECK(removed == "C++");
    CHECK(typed == "Ru"); // unchanged by the remove
}

TEST_CASE("TagInput: tag text and draft value are HTML-escaped", "[widgets][taginput]") {
    TagInput field("skills", {"<script>alert(1)</script>"}, "<b>");
    const std::string html = field.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
    CHECK(html.find("value=\"<b>\"") == std::string::npos);
    CHECK(html.find("value=\"&lt;b&gt;\"") != std::string::npos);
}

TEST_CASE("TagInput: the outer box's own style is patchable -- setOwnStyle() opts a container node into it",
          "[widgets][taginput]") {
    // Same shape as Splitter's own regression test: this node has
    // children (the tag strip and the draft field), so per Diff.cpp's
    // leaf/container split, its own inline style is only ever revisited
    // on a later render if it explicitly opted in via setOwnStyle().
    TagInput field("skills");
    field.style().background = lumina::style::Color::rgb(0x11, 0x22, 0x33);
    auto node = field.build();
    CHECK(!node.getOwnStyle().empty());
    CHECK(node.getOwnStyle().find("background-color:rgba(17,34,51,1);") != std::string::npos);
}
