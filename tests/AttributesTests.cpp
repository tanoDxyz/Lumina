#include "lumina/style/Attributes.h"

#include <catch2/catch_test_macros.hpp>

using lumina::style::Attributes;

TEST_CASE("Attributes: starts empty", "[attributes]") {
    Attributes attrs;
    CHECK(attrs.empty());
    CHECK(attrs.toHtml().empty());
    CHECK(attrs.getEntries().empty());
    CHECK_FALSE(attrs.has("aria-label"));
    CHECK(attrs.get("aria-label") == nullptr);
}

TEST_CASE("Attributes: set()/get()/has()", "[attributes]") {
    Attributes attrs;
    attrs.set("aria-label", "Increment");
    CHECK_FALSE(attrs.empty());
    CHECK(attrs.has("aria-label"));
    REQUIRE(attrs.get("aria-label") != nullptr);
    CHECK(*attrs.get("aria-label") == "Increment");
}

TEST_CASE("Attributes: set() with an existing name overwrites, does not duplicate", "[attributes]") {
    Attributes attrs;
    attrs.set("title", "first");
    attrs.set("title", "second");
    CHECK(attrs.getEntries().size() == 1);
    CHECK(*attrs.get("title") == "second");
}

TEST_CASE("Attributes: set() is chainable", "[attributes]") {
    Attributes attrs;
    attrs.set("a", "1").set("b", "2");
    CHECK(attrs.getEntries().size() == 2);
}

TEST_CASE("Attributes: remove()", "[attributes]") {
    Attributes attrs;
    attrs.set("a", "1").set("b", "2");
    attrs.remove("a");
    CHECK_FALSE(attrs.has("a"));
    CHECK(attrs.has("b"));
    CHECK(attrs.getEntries().size() == 1);
}

TEST_CASE("Attributes: remove() of a name that isn't set is a no-op", "[attributes]") {
    Attributes attrs;
    attrs.set("a", "1");
    attrs.remove("nonexistent");
    CHECK(attrs.getEntries().size() == 1);
}

TEST_CASE("Attributes: toHtml() escapes values and includes a leading space per entry", "[attributes]") {
    Attributes attrs;
    attrs.set("title", "a \"quoted\" & <tricky> value");
    const std::string html = attrs.toHtml();
    CHECK(html.starts_with(" title=\""));
    CHECK(html.find("&quot;quoted&quot;") != std::string::npos);
    CHECK(html.find("&amp;") != std::string::npos);
    CHECK(html.find("&lt;tricky&gt;") != std::string::npos);
}

TEST_CASE("Attributes: toHtml() appends a data-lumina-attr-keys marker listing every rendered name", "[attributes]") {
    Attributes attrs;
    attrs.set("aria-label", "one").set("data-testid", "two");
    const std::string html = attrs.toHtml();
    CHECK(html.find("data-lumina-attr-keys=\"aria-label data-testid\"") != std::string::npos);
}

TEST_CASE("Attributes: getEntries() preserves insertion order", "[attributes]") {
    Attributes attrs;
    attrs.set("z", "1").set("a", "2").set("m", "3");
    const auto& entries = attrs.getEntries();
    REQUIRE(entries.size() == 3);
    CHECK(entries[0].first == "z");
    CHECK(entries[1].first == "a");
    CHECK(entries[2].first == "m");
}
