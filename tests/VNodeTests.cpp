#include "lumina/core/VNode.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::VNode;

TEST_CASE("VNode: default construction is empty", "[vnode]") {
    VNode node;
    CHECK(node.getId().empty());
    CHECK(node.getOutput().empty());
    CHECK(node.getChildren().empty());
    CHECK(node.getOwnStyle().empty());
    CHECK_FALSE(node.getOwnValue().has_value());
    CHECK(node.getOwnAttributes().empty());
}

TEST_CASE("VNode: id/output constructor", "[vnode]") {
    VNode node("my-id", "<div id=\"my-id\"></div>");
    CHECK(node.getId() == "my-id");
    CHECK(node.getOutput() == "<div id=\"my-id\"></div>");
}

TEST_CASE("VNode: setOutput replaces output only", "[vnode]") {
    VNode node("id", "old");
    node.setOutput("new");
    CHECK(node.getOutput() == "new");
    CHECK(node.getId() == "id"); // unaffected
}

TEST_CASE("VNode: addChild appends without touching output", "[vnode]") {
    VNode parent("parent", "<div>fixed</div>");
    parent.addChild(VNode("child-a", "a"));
    parent.addChild(VNode("child-b", "b"));

    REQUIRE(parent.getChildren().size() == 2);
    CHECK(parent.getChildren()[0].getId() == "child-a");
    CHECK(parent.getChildren()[1].getId() == "child-b");
    // addChild's contract: it never touches output -- see VNode.h's doc
    // comment. Callers are responsible for folding child output into
    // their own.
    CHECK(parent.getOutput() == "<div>fixed</div>");
}

TEST_CASE("VNode: setOwnStyle", "[vnode]") {
    VNode node("id");
    CHECK(node.getOwnStyle().empty());
    node.setOwnStyle("color:red;");
    CHECK(node.getOwnStyle() == "color:red;");
}

TEST_CASE("VNode: setOwnValue", "[vnode]") {
    VNode node("id");
    CHECK_FALSE(node.getOwnValue().has_value());
    node.setOwnValue("hello");
    REQUIRE(node.getOwnValue().has_value());
    CHECK(*node.getOwnValue() == "hello");
}

TEST_CASE("VNode: setOwnAttributes", "[vnode]") {
    VNode node("id");
    CHECK(node.getOwnAttributes().empty());

    std::vector<std::pair<std::string, std::string>> attrs{
        {"aria-label", "Increment"}, {"data-testid", "inc-btn"}};
    node.setOwnAttributes(attrs);

    REQUIRE(node.getOwnAttributes().size() == 2);
    CHECK(node.getOwnAttributes()[0] == std::pair<std::string, std::string>{"aria-label", "Increment"});
    CHECK(node.getOwnAttributes()[1] == std::pair<std::string, std::string>{"data-testid", "inc-btn"});
}

TEST_CASE("escapeHtml escapes the five HTML-significant characters", "[vnode]") {
    CHECK(lumina::core::escapeHtml("plain text") == "plain text");
    CHECK(lumina::core::escapeHtml("<script>") == "&lt;script&gt;");
    CHECK(lumina::core::escapeHtml("a & b") == "a &amp; b");
    CHECK(lumina::core::escapeHtml("\"quoted\"") == "&quot;quoted&quot;");
    CHECK(lumina::core::escapeHtml("it's") == "it&#39;s");
    CHECK(lumina::core::escapeHtml("") == "");
}
