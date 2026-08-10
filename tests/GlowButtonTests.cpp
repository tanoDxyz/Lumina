#include "lumina/core/EventBinding.h"
#include "lumina/widgets/GlowButton.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::GlowButton;

namespace {
    // Same idiom EventBindingTests.cpp's own ScopedEventRouter uses.
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("GlowButton: build() produces a <button> wired for click events", "[widgets][glowbutton]") {
    GlowButton button("glow-btn", "Go");
    auto node = button.build();

    CHECK(node.getId() == "glow-btn");
    const std::string& html = node.getOutput();
    CHECK(html.find("<button") != std::string::npos);
    CHECK(html.find("id=\"glow-btn\"") != std::string::npos);
    CHECK(html.find("class=\"lumina-glow-button\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"click\"") != std::string::npos);
    CHECK(html.find(">Go<") != std::string::npos);
}

TEST_CASE("GlowButton: default glowColor becomes the effective color", "[widgets][glowbutton]") {
    GlowButton button("b", "Go", lumina::style::Color::rgb(1, 2, 3));
    const std::string html = button.build().getOutput();
    CHECK(html.find("color:rgba(1,2,3,1)") != std::string::npos);
}

TEST_CASE("GlowButton: setGlowColor() overrides the constructor default", "[widgets][glowbutton]") {
    GlowButton button("b", "Go", lumina::style::Color::rgb(1, 2, 3));
    button.setGlowColor(lumina::style::Color::rgb(9, 9, 9));
    const std::string html = button.build().getOutput();
    CHECK(html.find("color:rgba(9,9,9,1)") != std::string::npos);
    CHECK(html.find("color:rgba(1,2,3,1)") == std::string::npos);
}

TEST_CASE("GlowButton: an explicit style().textColor wins over glowColor", "[widgets][glowbutton]") {
    GlowButton button("b", "Go", lumina::style::Color::rgb(1, 2, 3));
    button.style().textColor = lumina::style::Color::rgb(200, 200, 200);
    const std::string html = button.build().getOutput();
    CHECK(html.find("color:rgba(200,200,200,1)") != std::string::npos);
    CHECK(html.find("color:rgba(1,2,3,1)") == std::string::npos);
}

TEST_CASE("GlowButton: setPulse(true) adds the pulse class, off by default", "[widgets][glowbutton]") {
    GlowButton button("b", "Go");
    CHECK(button.build().getOutput().find("lumina-glow-button-pulse") == std::string::npos);

    button.setPulse(true);
    CHECK(button.build().getOutput().find("lumina-glow-button-pulse") != std::string::npos);
}

TEST_CASE("GlowButton: label is HTML-escaped", "[widgets][glowbutton]") {
    GlowButton button("b", "<script>alert(1)</script>");
    const std::string html = button.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("GlowButton: custom attributes are appended and tracked", "[widgets][glowbutton]") {
    GlowButton button("b", "Go");
    button.attributes().set("aria-label", "Go now");
    const std::string html = button.build().getOutput();
    CHECK(html.find("aria-label=\"Go now\"") != std::string::npos);
    CHECK(html.find("data-lumina-attr-keys=\"aria-label\"") != std::string::npos);
}

TEST_CASE("GlowButton: onClick() fires through a real EventRouter dispatch",
          "[widgets][glowbutton][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    int calls = 0;
    GlowButton("glow-btn", "Go").onClick([&](const std::string&) { calls++; });

    const bool dispatched = scoped.router.dispatch("glow-btn", "click", "");
    CHECK(dispatched);
    CHECK(calls == 1);
}
