#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Autocomplete.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Autocomplete;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Autocomplete: build() carries its own id and the text field's live-input marker",
          "[widgets][autocomplete]") {
    Autocomplete field("search", "hel", "Search...");
    const std::string html = field.build().getOutput();
    CHECK(html.find("id=\"search\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"input\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"search\"") != std::string::npos);
    CHECK(html.find("value=\"hel\"") != std::string::npos);
    CHECK(html.find("placeholder=\"Search...\"") != std::string::npos);
}

TEST_CASE("Autocomplete: an empty suggestion list renders no dropdown at all", "[widgets][autocomplete]") {
    Autocomplete field("search");
    auto node = field.build();
    CHECK(node.getOutput().find("lumina-menu-panel") == std::string::npos);
    CHECK(node.getChildren().size() == 1); // just the text field, no dropdown child
}

TEST_CASE("Autocomplete: a non-empty suggestion list renders a dropdown with one button per entry",
          "[widgets][autocomplete]") {
    Autocomplete field("search");
    field.setSuggestions({"Hello", "Help", "Helmet"});
    auto node = field.build();
    const std::string& html = node.getOutput();
    CHECK(html.find("lumina-menu-panel") != std::string::npos);
    CHECK(html.find(">Hello</button>") != std::string::npos);
    CHECK(html.find(">Help</button>") != std::string::npos);
    CHECK(html.find(">Helmet</button>") != std::string::npos);
    CHECK(node.getChildren().size() == 2); // text field + dropdown
}

TEST_CASE("Autocomplete: every suggestion reports to this field's own id-select target, not its own id",
          "[widgets][autocomplete]") {
    Autocomplete field("search");
    field.setSuggestions({"Hello"});
    const std::string html = field.build().getOutput();
    CHECK(html.find("data-lumina-target=\"search-select\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"click\" data-lumina-target=\"search-select\" value=\"Hello\"") !=
          std::string::npos);
}

TEST_CASE("Autocomplete: clearing suggestions back to empty removes the dropdown again",
          "[widgets][autocomplete]") {
    Autocomplete field("search");
    field.setSuggestions({"Hello"});
    CHECK(field.build().getOutput().find("lumina-menu-panel") != std::string::npos);
    field.setSuggestions({});
    CHECK(field.build().getOutput().find("lumina-menu-panel") == std::string::npos);
}

TEST_CASE("Autocomplete: onInput() fires with the field's live value, distinct from onSelect()",
          "[widgets][autocomplete][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string typed, selected;
    Autocomplete field("search");
    field.onInput([&](const std::string& v) { typed = v; });
    field.onSelect([&](const std::string& v) { selected = v; });

    scoped.router.dispatch("search", "input", "hel");
    CHECK(typed == "hel");
    CHECK(selected.empty());

    scoped.router.dispatch("search-select", "click", "Hello");
    CHECK(selected == "Hello");
    CHECK(typed == "hel"); // unchanged by the select
}

TEST_CASE("Autocomplete: labels and values are HTML-escaped", "[widgets][autocomplete]") {
    Autocomplete field("search", "<b>", "");
    field.setSuggestions({"<script>alert(1)</script>"});
    const std::string html = field.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
    CHECK(html.find("value=\"<b>\"") == std::string::npos);
    CHECK(html.find("value=\"&lt;b&gt;\"") != std::string::npos);
}
