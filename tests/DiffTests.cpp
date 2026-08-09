#include "lumina/core/Diff.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::AddChildOp;
using lumina::core::PatchOp;
using lumina::core::RemoveChildOp;
using lumina::core::SetAttributesOp;
using lumina::core::SetOutputOp;
using lumina::core::SetStyleOp;
using lumina::core::SetValueOp;
using lumina::core::VNode;
using lumina::core::diffTrees;

namespace {
    // Finds the first patch of type Op targeting `id`, or nullptr. Keeps
    // test assertions focused on "does the expected patch exist" rather
    // than "is it at exactly index N", since patch order is an
    // implementation detail (traversal order), not part of the contract
    // any of these tests are checking.
    template <typename Op>
    const Op* find(const std::vector<PatchOp>& patches, const std::string& id) {
        for (const auto& patch : patches) {
            if (const auto* op = std::get_if<Op>(&patch); op && op->targetId == id) {
                return op;
            }
        }
        return nullptr;
    }

    template <typename Op>
    int count(const std::vector<PatchOp>& patches) {
        int n = 0;
        for (const auto& patch : patches) {
            if (std::holds_alternative<Op>(patch)) n++;
        }
        return n;
    }
}

TEST_CASE("Diff: identical trees produce no patches", "[diff]") {
    VNode a("root", "<div id=\"root\">hello</div>");
    VNode b("root", "<div id=\"root\">hello</div>");
    CHECK(diffTrees(a, b).empty());
}

TEST_CASE("Diff: a changed leaf produces SetOutputOp", "[diff]") {
    VNode oldTree("label", "<span id=\"label\">old</span>");
    VNode newTree("label", "<span id=\"label\">new</span>");

    auto patches = diffTrees(oldTree, newTree);
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetOutputOp>(patches, "label");
    REQUIRE(op != nullptr);
    CHECK(op->html == "<span id=\"label\">new</span>");
}

TEST_CASE("Diff: root id mismatch replaces the whole root with one SetOutputOp", "[diff]") {
    VNode oldTree("old-root", "<div id=\"old-root\">a</div>");
    VNode newTree("new-root", "<div id=\"new-root\">b</div>");

    auto patches = diffTrees(oldTree, newTree);
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetOutputOp>(patches, "new-root");
    REQUIRE(op != nullptr);
    CHECK(op->html == "<div id=\"new-root\">b</div>");
}

TEST_CASE("Diff: a container's own style change patches independently of children", "[diff]") {
    // Precondition (see Diff.h's @warning): parent output must actually
    // include children's output for the short-circuit/leaf logic to be
    // meaningful. Built by hand here to mirror exactly what Row/Column's
    // build() produces.
    auto makeTree = [](const std::string& style) {
        VNode child("child", "<span id=\"child\">same</span>");
        std::string html = "<div id=\"root\" style=\"" + style + "\"><span id=\"child\">same</span></div>";
        VNode root("root", html);
        root.setOwnStyle(style);
        root.addChild(child);
        return root;
    };

    VNode oldTree = makeTree("color:red;");
    VNode newTree = makeTree("color:blue;");

    auto patches = diffTrees(oldTree, newTree);
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetStyleOp>(patches, "root");
    REQUIRE(op != nullptr);
    CHECK(op->style == "color:blue;");
    // Critically: no SetOutputOp for root, and no patch at all for the
    // unchanged child -- a style-only change must not touch children.
    CHECK(find<SetOutputOp>(patches, "root") == nullptr);
    CHECK(find<SetOutputOp>(patches, "child") == nullptr);
}

TEST_CASE("Diff: a container's own attribute change patches independently of children/style", "[diff]") {
    auto makeTree = [](const std::string& value) {
        VNode child("child", "<span id=\"child\">same</span>");
        std::string html = "<div id=\"root\" data-count=\"" + value +
                            "\"><span id=\"child\">same</span></div>";
        VNode root("root", html);
        root.setOwnAttributes({{"data-count", value}});
        root.addChild(child);
        return root;
    };

    VNode oldTree = makeTree("0");
    VNode newTree = makeTree("1");

    auto patches = diffTrees(oldTree, newTree);
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetAttributesOp>(patches, "root");
    REQUIRE(op != nullptr);
    REQUIRE(op->attributes.size() == 1);
    CHECK(op->attributes[0] == std::pair<std::string, std::string>{"data-count", "1"});
    CHECK(find<SetOutputOp>(patches, "root") == nullptr);
    CHECK(find<SetStyleOp>(patches, "root") == nullptr);
}

TEST_CASE("Diff: a container's style and attributes can both change in the same render", "[diff]") {
    // Precondition (see Diff.h's @warning, and DiffTests' own earlier
    // mistakes above): `output` must actually embed style/attr, or the
    // top-level output-equality short-circuit fires before either branch
    // below is ever reached, exactly the failure mode this file's first
    // draft ran into for this and three other cases.
    auto makeTree = [](const std::string& style, const std::string& attr) {
        VNode child("child", "x");
        std::string html = "<div id=\"root\" style=\"" + style + "\" data-x=\"" + attr + "\">x</div>";
        VNode root("root", html);
        root.setOwnStyle(style);
        root.setOwnAttributes({{"data-x", attr}});
        root.addChild(child);
        return root;
    };

    auto patches = diffTrees(makeTree("a", "1"), makeTree("b", "2"));
    CHECK(find<SetStyleOp>(patches, "root") != nullptr);
    CHECK(find<SetAttributesOp>(patches, "root") != nullptr);
}

TEST_CASE("Diff: a value-bearing node never emits SetOutputOp, regardless of what changed", "[diff]") {
    auto makeInput = [](const std::string& style, const std::string& value, const std::string& attrValue) {
        std::string html = "<input id=\"field\" style=\"" + style + "\" value=\"" + value +
                            "\" aria-label=\"" + attrValue + "\">";
        VNode node("field", html);
        node.setOwnStyle(style);
        node.setOwnValue(value);
        node.setOwnAttributes({{"aria-label", attrValue}});
        return node;
    };

    SECTION("value changes") {
        auto patches = diffTrees(makeInput("s", "old", "a"), makeInput("s", "new", "a"));
        REQUIRE(patches.size() == 1);
        const auto* op = find<SetValueOp>(patches, "field");
        REQUIRE(op != nullptr);
        CHECK(op->value == "new");
    }

    SECTION("style changes") {
        auto patches = diffTrees(makeInput("old-style", "v", "a"), makeInput("new-style", "v", "a"));
        REQUIRE(patches.size() == 1);
        CHECK(find<SetStyleOp>(patches, "field") != nullptr);
    }

    SECTION("attributes change") {
        auto patches = diffTrees(makeInput("s", "v", "old"), makeInput("s", "v", "new"));
        REQUIRE(patches.size() == 1);
        CHECK(find<SetAttributesOp>(patches, "field") != nullptr);
    }

    SECTION("all three change at once, still no SetOutputOp") {
        auto patches = diffTrees(makeInput("s1", "v1", "a1"), makeInput("s2", "v2", "a2"));
        CHECK(find<SetOutputOp>(patches, "field") == nullptr);
        CHECK(find<SetStyleOp>(patches, "field") != nullptr);
        CHECK(find<SetValueOp>(patches, "field") != nullptr);
        CHECK(find<SetAttributesOp>(patches, "field") != nullptr);
    }

    SECTION("nothing changes -- identical output short-circuits before any of this") {
        auto patches = diffTrees(makeInput("s", "v", "a"), makeInput("s", "v", "a"));
        CHECK(patches.empty());
    }
}

TEST_CASE("Diff: a new child produces AddChildOp", "[diff]") {
    VNode oldParent("list", "<div id=\"list\"></div>");

    VNode child("item-1", "<div id=\"item-1\">one</div>");
    VNode newParent("list", "<div id=\"list\"><div id=\"item-1\">one</div></div>");
    newParent.addChild(child);

    auto patches = diffTrees(oldParent, newParent);
    REQUIRE(patches.size() == 1);
    const auto* op = std::get_if<AddChildOp>(&patches[0]);
    REQUIRE(op != nullptr);
    CHECK(op->parentId == "list");
    CHECK(op->targetId == "item-1");
    CHECK(op->html == "<div id=\"item-1\">one</div>");
}

TEST_CASE("Diff: a removed child produces RemoveChildOp", "[diff]") {
    // Keeps one child in both trees so the parent stays classified as a
    // container throughout -- see the "removing every child" test below
    // for what happens when it doesn't.
    VNode kept("kept", "<div id=\"kept\">kept</div>");
    VNode removed("item-1", "<div id=\"item-1\">one</div>");
    VNode oldParent("list", "<div id=\"list\"><div id=\"kept\">kept</div><div id=\"item-1\">one</div></div>");
    oldParent.addChild(kept);
    oldParent.addChild(removed);

    VNode newParent("list", "<div id=\"list\"><div id=\"kept\">kept</div></div>");
    newParent.addChild(kept);

    auto patches = diffTrees(oldParent, newParent);
    REQUIRE(patches.size() == 1);
    const auto* op = std::get_if<RemoveChildOp>(&patches[0]);
    REQUIRE(op != nullptr);
    CHECK(op->parentId == "list");
    CHECK(op->targetId == "item-1");
}

TEST_CASE("Diff: removing every child degrades the parent to a leaf, producing SetOutputOp not RemoveChildOp",
          "[diff]") {
    // A container whose *new* render has zero children is classified as
    // a leaf (see Diff.cpp: `if (newNode.getChildren().empty())` runs
    // before any container-only logic) -- so it's replaced wholesale via
    // SetOutputOp rather than emitting one RemoveChildOp per child that
    // vanished. Worth knowing, not a bug: an empty container's `output`
    // is usually small anyway.
    VNode child("item-1", "<div id=\"item-1\">one</div>");
    VNode oldParent("list", "<div id=\"list\"><div id=\"item-1\">one</div></div>");
    oldParent.addChild(child);

    VNode newParent("list", "<div id=\"list\"></div>"); // no children added at all

    auto patches = diffTrees(oldParent, newParent);
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetOutputOp>(patches, "list");
    REQUIRE(op != nullptr);
    CHECK(op->html == "<div id=\"list\"></div>");
    CHECK(find<RemoveChildOp>(patches, "item-1") == nullptr);
}

TEST_CASE("Diff: children are matched by id, not position -- reordering alone produces no patches", "[diff]") {
    auto makeParent = [](bool swapped) {
        VNode a("a", "<span id=\"a\">A</span>");
        VNode b("b", "<span id=\"b\">B</span>");
        std::string html = swapped
            ? "<div id=\"list\"><span id=\"b\">B</span><span id=\"a\">A</span></div>"
            : "<div id=\"list\"><span id=\"a\">A</span><span id=\"b\">B</span></div>";
        VNode parent("list", html);
        if (swapped) {
            parent.addChild(b);
            parent.addChild(a);
        } else {
            parent.addChild(a);
            parent.addChild(b);
        }
        return parent;
    };

    // Same two children, same content, different order -- no child's own
    // id/output changed, so nothing should be patched. (The parent's own
    // `output` string differs due to the reorder, but the parent is a
    // container -- see Diff.h -- so that alone doesn't emit anything;
    // only ownStyle/ownAttributes/children are checked for a container.)
    auto patches = diffTrees(makeParent(false), makeParent(true));
    CHECK(patches.empty());
}

TEST_CASE("Diff: one child added and one removed in the same render", "[diff]") {
    VNode keep("keep", "keep-content");
    VNode removed("gone", "gone-content");
    VNode oldParent("list", "keep-content,gone-content"); // must reflect children -- see Diff.h's @warning
    oldParent.addChild(keep);
    oldParent.addChild(removed);

    VNode added("new", "new-content");
    VNode newParent("list", "keep-content,new-content");
    newParent.addChild(keep);
    newParent.addChild(added);

    auto patches = diffTrees(oldParent, newParent);
    REQUIRE(count<AddChildOp>(patches) == 1);
    REQUIRE(count<RemoveChildOp>(patches) == 1);
    CHECK(find<AddChildOp>(patches, "new") != nullptr);
    CHECK(find<RemoveChildOp>(patches, "gone") != nullptr);
    // "keep" is present in both, unchanged content -- no patch for it.
    CHECK(find<SetOutputOp>(patches, "keep") == nullptr);
}

TEST_CASE("Diff: a leaf grandchild change is found through an unchanged intermediate container", "[diff]") {
    auto makeTree = [](const std::string& leafText) {
        VNode leaf("leaf", "<span id=\"leaf\">" + leafText + "</span>");
        std::string leafHtml = leaf.getOutput();
        VNode mid("mid", "<div id=\"mid\">" + leafHtml + "</div>");
        mid.addChild(leaf);
        std::string midHtml = mid.getOutput();
        VNode root("root", "<div id=\"root\">" + midHtml + "</div>");
        root.addChild(mid);
        return root;
    };

    auto patches = diffTrees(makeTree("old"), makeTree("new"));
    // Leaf changed -> SetOutputOp for the leaf specifically, nothing for
    // the untouched intermediate container or root beyond recursion.
    REQUIRE(patches.size() == 1);
    const auto* op = find<SetOutputOp>(patches, "leaf");
    REQUIRE(op != nullptr);
    CHECK(op->html == "<span id=\"leaf\">new</span>");
}
