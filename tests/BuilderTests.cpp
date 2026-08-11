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

// --- SuppressAutoRegister ---------------------------------------------------
namespace {
    // Mirrors the exact hazard shape this guard exists to fix: a helper
    // function that builds a subtree the traditional way -- a named
    // local, explicit addChild(), an explicit `return ....build();` --
    // rather than as a bare-temporary DSL statement. Called from inside
    // some *other*, unrelated active BuilderScope, `inner`'s own
    // destructor would otherwise auto-register a second, spurious copy
    // of itself directly into that outer scope, on top of whatever this
    // function's own caller does with its return value.
    lumina::core::VNode buildSubtreeWithoutGuard() {
        Column inner("inner");
        inner.addChild(Label("leaf", "hi").build());
        return inner.build();
    }

    lumina::core::VNode buildSubtreeWithGuard() {
        lumina::core::SuppressAutoRegister noAuto;
        Column inner("inner");
        inner.addChild(Label("leaf", "hi").build());
        return inner.build();
    }
} // namespace

TEST_CASE("Builder: without a guard, a helper's own named local (and even a bare temporary it "
          "explicitly .build()s) double-register into an unrelated active outer scope -- the "
          "hazard SuppressAutoRegister exists to fix",
          "[builder]") {
    Row outer(RowProps{.id = "outer"}, [] {
        lumina::core::registerWithCurrentParent(buildSubtreeWithoutGuard());
    });
    auto node = outer.build();
    // Three children, not the intended one: the explicit
    // registerWithCurrentParent() call above (the correctly-nested
    // "inner" containing "leaf"), *plus* two independent leaks -- "inner"
    // itself (a named local, its own destructor firing while "outer" is
    // still the active parent) and "leaf" a second time (a bare
    // temporary explicitly .build()'d inline, same hazard, independent
    // source -- see this test's own name).
    CHECK(node.getChildren().size() == 3);
}

TEST_CASE("Builder: SuppressAutoRegister makes the same helper safe to call from inside an "
          "active outer scope",
          "[builder]") {
    Row outer(RowProps{.id = "outer"}, [] {
        lumina::core::registerWithCurrentParent(buildSubtreeWithGuard());
    });
    auto node = outer.build();
    REQUIRE(node.getChildren().size() == 1);
    CHECK(node.getChildren()[0].getId() == "inner");
    REQUIRE(node.getChildren()[0].getChildren().size() == 1);
    CHECK(node.getChildren()[0].getChildren()[0].getId() == "leaf");
}

TEST_CASE("Builder: SuppressAutoRegister is a no-op-preserving guard when nothing was active "
          "to begin with",
          "[builder]") {
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
    auto node = buildSubtreeWithGuard();
    CHECK(node.getId() == "inner");
    CHECK_FALSE(lumina::core::hasActiveBuilderParent());
}

TEST_CASE("Builder: hasActiveBuilderParent() reports false while a SuppressAutoRegister guard "
          "is active, even with a real parent further down the stack",
          "[builder]") {
    Row outer(RowProps{.id = "outer"}, [] {
        CHECK(lumina::core::hasActiveBuilderParent());
        {
            lumina::core::SuppressAutoRegister noAuto;
            CHECK_FALSE(lumina::core::hasActiveBuilderParent());
        }
        CHECK(lumina::core::hasActiveBuilderParent());
    });
    outer.build();
}

TEST_CASE("Builder: nested SuppressAutoRegister guards restore the outer suppressed state "
          "correctly, not the real parent underneath both",
          "[builder]") {
    Row outer(RowProps{.id = "outer"}, [] {
        lumina::core::SuppressAutoRegister first;
        {
            lumina::core::SuppressAutoRegister second;
            CHECK_FALSE(lumina::core::hasActiveBuilderParent());
        }
        // Still suppressed -- `first` is still active, even though
        // "outer"'s own real BuilderScope is technically further down.
        CHECK_FALSE(lumina::core::hasActiveBuilderParent());
        // A registration attempt here must still be swallowed, not
        // reach "outer".
        lumina::core::registerWithCurrentParent(Label("stray", "should not attach").build());
    });
    auto node = outer.build();
    CHECK(node.getChildren().empty());
}
