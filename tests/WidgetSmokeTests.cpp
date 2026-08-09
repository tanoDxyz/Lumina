#include "lumina/layouts/Row.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/TextInput.h"

#include <catch2/catch_test_macros.hpp>

using lumina::layouts::Row;
using lumina::widgets::Button;
using lumina::widgets::TextInput;

TEST_CASE("Button: build() produces a <button> wired for click events", "[widgets][button]") {
    Button button("inc-btn", "Increment");
    auto node = button.build();

    CHECK(node.getId() == "inc-btn");
    const std::string& html = node.getOutput();
    CHECK(html.find("<button") != std::string::npos);
    CHECK(html.find("id=\"inc-btn\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"click\"") != std::string::npos);
    CHECK(html.find(">Increment<") != std::string::npos);
    // A leaf with no style/attributes set -- no style attribute emitted.
    CHECK(html.find("style=") == std::string::npos);
}

TEST_CASE("Button: label is HTML-escaped", "[widgets][button]") {
    Button button("b", "<script>alert(1)</script>");
    auto node = button.build();
    CHECK(node.getOutput().find("<script>") == std::string::npos);
    CHECK(node.getOutput().find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("Button: style() is reflected in the rendered output", "[widgets][button]") {
    Button button("b", "Go");
    button.style().background = lumina::style::Color::rgb(255, 0, 0);
    auto node = button.build();
    CHECK(node.getOutput().find("background-color:rgba(255,0,0,1);") != std::string::npos);
}

TEST_CASE("Button: custom attributes are appended and tracked as data-lumina-attr-keys", "[widgets][button]") {
    Button button("b", "Go");
    button.attributes().set("aria-label", "Go now");
    auto node = button.build();
    CHECK(node.getOutput().find("aria-label=\"Go now\"") != std::string::npos);
    CHECK(node.getOutput().find("data-lumina-attr-keys=\"aria-label\"") != std::string::npos);
}

TEST_CASE("TextInput: build() opts into the value-patching path via setOwnValue", "[widgets][textinput]") {
    TextInput input("name", "Ada", "Enter your name");
    auto node = input.build();

    CHECK(node.getId() == "name");
    REQUIRE(node.getOwnValue().has_value());
    CHECK(*node.getOwnValue() == "Ada");

    const std::string& html = node.getOutput();
    CHECK(html.find("type=\"text\"") != std::string::npos);
    CHECK(html.find("value=\"Ada\"") != std::string::npos);
    CHECK(html.find("placeholder=\"Enter your name\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"change\"") != std::string::npos);
}

TEST_CASE("TextInput: empty placeholder is omitted entirely", "[widgets][textinput]") {
    TextInput input("name", "", "");
    auto node = input.build();
    CHECK(node.getOutput().find("placeholder") == std::string::npos);
}

TEST_CASE("TextInput: ownAttributes is set (closes the value-bearing-leaf attribute bug)", "[widgets][textinput]") {
    TextInput input("name", "value");
    input.attributes().set("required", "true");
    auto node = input.build();
    // Must be tracked via ownAttributes, not just baked into `output` --
    // this node bypasses the plain leaf comparison path entirely (see
    // Diff.cpp's ownValue branch), so ownAttributes is the only thing
    // that lets a later attribute-only change ever get patched.
    REQUIRE(node.getOwnAttributes().size() == 1);
    CHECK(node.getOwnAttributes()[0] == std::pair<std::string, std::string>{"required", "true"});
}

TEST_CASE("Row: build() is a flex container carrying its children", "[widgets][row]") {
    Row row("controls");
    row.addChild(Button("a", "A").build());
    row.addChild(Button("b", "B").build());
    auto node = row.build();

    CHECK(node.getId() == "controls");
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "a");
    CHECK(node.getChildren()[1].getId() == "b");

    const std::string& html = node.getOutput();
    CHECK(html.find("display:flex;flex-direction:row;") != std::string::npos);
    // Container's own style is tracked separately for SetStyleOp patching.
    CHECK(node.getOwnStyle().find("display:flex;flex-direction:row;") != std::string::npos);
}

TEST_CASE("Row: reverse flag emits row-reverse without touching child order", "[widgets][row]") {
    Row row("controls", /*reverse=*/true);
    row.addChild(Button("a", "A").build());
    row.addChild(Button("b", "B").build());
    auto node = row.build();

    CHECK(node.getOutput().find("flex-direction:row-reverse;") != std::string::npos);
    // DOM/tree order is unaffected -- reverse is purely visual (CSS), not
    // a reordering of the underlying children list. See Row's own doc
    // comment.
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "a");
    CHECK(node.getChildren()[1].getId() == "b");
}

TEST_CASE("Row: custom attributes on the container are tracked via ownAttributes", "[widgets][row]") {
    Row row("controls");
    row.attributes().set("data-testid", "controls-row");
    auto node = row.build();
    REQUIRE(node.getOwnAttributes().size() == 1);
    CHECK(node.getOwnAttributes()[0] == std::pair<std::string, std::string>{"data-testid", "controls-row"});
    CHECK(node.getOutput().find("data-testid=\"controls-row\"") != std::string::npos);
}
