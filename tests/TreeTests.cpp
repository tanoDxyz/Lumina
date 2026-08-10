#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Tree.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Tree;

namespace {
    // Same idiom EventBindingTests.cpp's own ScopedEventRouter uses.
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Tree: a leaf node has no chevron and renders its label", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{.id = "a", .label = "Alpha"});

    const std::string html = tree.build().getOutput();
    CHECK(html.find("Alpha") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"t\"") == std::string::npos); // no chevron target for a leaf
}

TEST_CASE("Tree: a collapsed node's children are not rendered at all", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{
        .id = "a", .label = "Alpha", .expanded = false,
        .children = {Tree::Node{.id = "a1", .label = "Alpha-child"}},
    });

    const std::string html = tree.build().getOutput();
    CHECK(html.find("Alpha") != std::string::npos);
    CHECK(html.find("Alpha-child") == std::string::npos);
}

TEST_CASE("Tree: an expanded node's children are rendered", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{
        .id = "a", .label = "Alpha", .expanded = true,
        .children = {Tree::Node{.id = "a1", .label = "Alpha-child"}},
    });

    const std::string html = tree.build().getOutput();
    CHECK(html.find("Alpha-child") != std::string::npos);
}

TEST_CASE("Tree: a node with children gets a chevron reporting to the tree's own id", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{
        .id = "a", .label = "Alpha",
        .children = {Tree::Node{.id = "a1", .label = "Child"}},
    });

    const std::string html = tree.build().getOutput();
    CHECK(html.find("value=\"a\" data-lumina-event=\"click\" data-lumina-target=\"t\"") != std::string::npos);
}

TEST_CASE("Tree: a node with checked set shows a checkbox reporting to id-check", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{.id = "a", .label = "Alpha", .checked = false});

    const std::string html = tree.build().getOutput();
    CHECK(html.find("data-lumina-target=\"t-check\"") != std::string::npos);
}

TEST_CASE("Tree: a node without checked shows no checkbox", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{.id = "a", .label = "Alpha"});

    const std::string html = tree.build().getOutput();
    CHECK(html.find("data-lumina-target=\"t-check\"") == std::string::npos);
}

TEST_CASE("Tree: label click reports to id-select", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{.id = "a", .label = "Alpha"});

    const std::string html = tree.build().getOutput();
    CHECK(html.find("value=\"a\" data-lumina-event=\"click\" data-lumina-target=\"t-select\"") != std::string::npos);
}

TEST_CASE("Tree: onToggle/onSelect/onCheck wire to three independent targets", "[widgets][tree][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string toggled, selected, checked;
    Tree("t")
        .onToggle([&](const std::string& v) { toggled = v; })
        .onSelect([&](const std::string& v) { selected = v; })
        .onCheck([&](const std::string& v) { checked = v; });

    scoped.router.dispatch("t", "click", "node-a");
    scoped.router.dispatch("t-select", "click", "node-b");
    scoped.router.dispatch("t-check", "click", "node-c");

    CHECK(toggled == "node-a");
    CHECK(selected == "node-b");
    CHECK(checked == "node-c");
}

TEST_CASE("Tree: label is HTML-escaped", "[widgets][tree]") {
    Tree tree("t");
    tree.addNode(Tree::Node{.id = "a", .label = "<script>alert(1)</script>"});

    const std::string html = tree.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("Tree: build() carries the tree's own id", "[widgets][tree]") {
    Tree tree("my-tree");
    auto node = tree.build();
    CHECK(node.getId() == "my-tree");
    CHECK(node.getOutput().find("id=\"my-tree\"") != std::string::npos);
}
