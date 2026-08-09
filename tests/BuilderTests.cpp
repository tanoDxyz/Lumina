#include "lumina/core/Builder.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Picker.h"

#include <catch2/catch_test_macros.hpp>

using namespace lumina::layouts;
using namespace lumina::widgets;

TEST_CASE("Builder: the exact requested syntax -- Row with Button and Picker children", "[builder]") {
    Row row(RowProps{.id = "controls", .gap = 12}, [] {
        Button("inc-btn", "Increment");
        Picker("mode-picker", {{"a", "Mode A"}, {"b", "Mode B"}}, "a");
    });

    auto node = row.build();
    CHECK(node.getId() == "controls");
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "inc-btn");
    CHECK(node.getChildren()[1].getId() == "mode-picker");
    CHECK(node.getOwnStyle().find("gap:12px;") != std::string::npos);
}

TEST_CASE("Builder: a fluent setter called after construction is reflected at registration time", "[builder]") {
    // The core correctness question: does the widget's destructor (which
    // does the actual registering) see the fully-configured object, or a
    // stale snapshot taken at construction time? It must see the former --
    // .setLabel() runs on the temporary *before* the statement ends and
    // the destructor fires.
    Row row(RowProps{.id = "row"}, [] {
        Button("btn", "original").setLabel("renamed");
    });

    auto node = row.build();
    REQUIRE(node.getChildren().size() == 1);
    CHECK(node.getChildren()[0].getOutput().find(">renamed<") != std::string::npos);
    CHECK(node.getChildren()[0].getOutput().find(">original<") == std::string::npos);
}

TEST_CASE("Builder: multiple children register in construction order", "[builder]") {
    Row row(RowProps{.id = "row"}, [] {
        Label("a", "A");
        Label("b", "B");
        Label("c", "C");
    });

    auto node = row.build();
    REQUIRE(node.getChildren().size() == 3);
    CHECK(node.getChildren()[0].getId() == "a");
    CHECK(node.getChildren()[1].getId() == "b");
    CHECK(node.getChildren()[2].getId() == "c");
}

TEST_CASE("Builder: a Row nested inside a Column's body attaches as a single child", "[builder]") {
    Column outer(ColumnProps{.id = "outer"}, [] {
        Row(RowProps{.id = "inner-row"}, [] {
            Button("a", "A");
            Button("b", "B");
        });
        Label("footer", "done");
    });

    auto node = outer.build();
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "inner-row");
    CHECK(node.getChildren()[1].getId() == "footer");

    // The nested Row's own two children were captured correctly too --
    // this is what proves the parent stack is genuinely a stack (push/pop
    // nesting), not a single overwritable slot.
    REQUIRE(node.getChildren()[0].getChildren().size() == 2);
    CHECK(node.getChildren()[0].getChildren()[0].getId() == "a");
    CHECK(node.getChildren()[0].getChildren()[1].getId() == "b");
}

TEST_CASE("Builder: Card's builder-body form works the same way, with its own starting-point defaults",
          "[builder]") {
    Card card(CardProps{.id = "card"}, [] {
        Label("only-child", "hi");
    });

    auto node = card.build();
    REQUIRE(node.getChildren().size() == 1);
    CHECK(node.getChildren()[0].getId() == "only-child");
    // Card's usual defaults (cornerRadius/padding/gap) still apply in the
    // builder-body form -- it's not a different widget, just a different
    // way to populate children (see Card.cpp's builder-body constructor).
    CHECK(node.getOwnStyle().find("border-radius:8px;") != std::string::npos);
}

TEST_CASE("Builder: CardProps.gap overrides the 8px default", "[builder]") {
    Card card(CardProps{.id = "card", .gap = 20}, [] {});
    auto node = card.build();
    CHECK(node.getOwnStyle().find("gap:20px;") != std::string::npos);
}

TEST_CASE("Builder: explicit addChild() still works exactly as before -- fully backward compatible",
          "[builder]") {
    Row row("controls"); // the traditional constructor, no Props/body at all
    row.addChild(Button("a", "A").build());
    row.addChild(Picker("b", {{"x", "X"}}, "x").build());

    auto node = row.build();
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "a");
    CHECK(node.getChildren()[1].getId() == "b");
}

TEST_CASE("Builder: a widget built outside any active builder scope registers nowhere -- pure no-op",
          "[builder]") {
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
    {
        Button b("standalone", "Standalone");
        // Destructor fires at end of this block; no active BuilderScope
        // exists, so registerWithCurrentParent() must be a complete no-op
        // -- nothing to observe here except that it doesn't crash or
        // otherwise misbehave, and that the parent stack is genuinely
        // still empty afterward.
    }
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
}

TEST_CASE("Builder: hasActiveBuilderParent() reflects the current scope depth correctly", "[builder]") {
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
    Row row(RowProps{.id = "row"}, [] {
        CHECK(lumina::core::hasActiveBuilderParent());
    });
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
}

TEST_CASE("Builder: an exception inside a builder body still pops the parent scope (RAII, not manual)",
          "[builder]") {
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
    try {
        Row row(RowProps{.id = "row"}, [] {
            Button("a", "A");
            throw std::runtime_error("boom");
        });
        FAIL("expected an exception to propagate");
    } catch (const std::runtime_error&) {
        // expected
    }
    // If BuilderScope's destructor didn't run during unwinding, this
    // would still report true and corrupt every subsequent test in this
    // binary that checks the parent stack.
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
}

TEST_CASE("Builder: an empty body registers zero children, not an error", "[builder]") {
    Row row(RowProps{.id = "empty-row"}, [] {});
    auto node = row.build();
    CHECK(node.getChildren().empty());
}
