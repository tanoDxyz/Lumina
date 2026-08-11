#include "lumina/core/EventBinding.h"
#include "lumina/widgets/SortableList.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::SortableList;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

// --- indexForPosition(): the drag-to-slot math -----------------------------
TEST_CASE("SortableList: a position inside the first item's own height resolves to slot 0",
          "[widgets][sortablelist]") {
    CHECK(SortableList::indexForPosition(10.0, 44.0f, 5) == 0);
}

TEST_CASE("SortableList: a position past every item clamps to the last slot, not out of range",
          "[widgets][sortablelist]") {
    CHECK(SortableList::indexForPosition(10000.0, 44.0f, 5) == 4);
}

TEST_CASE("SortableList: a negative position clamps to the first slot", "[widgets][sortablelist]") {
    CHECK(SortableList::indexForPosition(-50.0, 44.0f, 5) == 0);
}

TEST_CASE("SortableList: a position exactly on an item boundary resolves to that later item",
          "[widgets][sortablelist]") {
    // 44px tall rows: y=88 is exactly the top edge of the third row (index 2).
    CHECK(SortableList::indexForPosition(88.0, 44.0f, 5) == 2);
    CHECK(SortableList::indexForPosition(87.9, 44.0f, 5) == 1);
}

TEST_CASE("SortableList: calling indexForPosition() twice for the same position gives the same "
          "slot -- idempotent, not incremental",
          "[widgets][sortablelist]") {
    CHECK(SortableList::indexForPosition(120.0, 44.0f, 5) == SortableList::indexForPosition(120.0, 44.0f, 5));
}

TEST_CASE("SortableList: an empty list resolves any position to slot 0 without dividing by zero",
          "[widgets][sortablelist]") {
    CHECK(SortableList::indexForPosition(100.0, 44.0f, 0) == 0);
}

// --- build(): structure -----------------------------------------------------
TEST_CASE("SortableList: build() carries its own id and one row per item", "[widgets][sortablelist]") {
    SortableList list("todo", {"Buy milk", "Walk dog", "Write code"});
    auto node = list.build();
    CHECK(node.getId() == "todo");
    CHECK(node.getChildren().size() == 3);
    const std::string& html = node.getOutput();
    CHECK(html.find(">Buy milk<") != std::string::npos);
    CHECK(html.find(">Walk dog<") != std::string::npos);
    CHECK(html.find(">Write code<") != std::string::npos);
}

TEST_CASE("SortableList: each item's own handle carries a distinct target and measures against "
          "the list's own outer container",
          "[widgets][sortablelist]") {
    SortableList list("todo", {"A", "B"});
    const std::string html = list.build().getOutput();
    CHECK(html.find("id=\"todo-item-0\"") != std::string::npos);
    CHECK(html.find("id=\"todo-item-1\"") != std::string::npos);
    CHECK(html.find("data-lumina-drag=\"1\" data-lumina-drag-relative-to=\"todo\" data-lumina-target=\"todo-item-0\"") !=
          std::string::npos);
    CHECK(html.find("data-lumina-drag=\"1\" data-lumina-drag-relative-to=\"todo\" data-lumina-target=\"todo-item-1\"") !=
          std::string::npos);
}

TEST_CASE("SortableList: setDragOverIndex() highlights exactly one row's own top border",
          "[widgets][sortablelist]") {
    SortableList list("todo", {"A", "B", "C"});
    list.setDragOverIndex(1);
    auto node = list.build();
    const auto& rows = node.getChildren();
    CHECK(rows.at(0).getOutput().find("border-top:2px solid transparent") != std::string::npos);
    CHECK(rows.at(1).getOutput().find("border-top:2px solid var(--lumina-primary)") != std::string::npos);
    CHECK(rows.at(2).getOutput().find("border-top:2px solid transparent") != std::string::npos);
}

TEST_CASE("SortableList: clearing setDragOverIndex(std::nullopt) removes every row's highlight",
          "[widgets][sortablelist]") {
    SortableList list("todo", {"A", "B"});
    list.setDragOverIndex(0);
    CHECK(list.build().getChildren().at(0).getOutput().find("var(--lumina-primary)") != std::string::npos);
    list.setDragOverIndex(std::nullopt);
    const auto html = list.build().getOutput();
    CHECK(html.find("var(--lumina-primary)") == std::string::npos);
}

TEST_CASE("SortableList: item text is HTML-escaped", "[widgets][sortablelist]") {
    SortableList list("todo", {"<script>alert(1)</script>"});
    const std::string html = list.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

// --- onItemDragStart/onItemDrag/onItemDragEnd -------------------------------
TEST_CASE("SortableList: each event registers one handler per rendered item, reporting its own "
          "index and the gesture's raw value",
          "[widgets][sortablelist][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::vector<std::pair<std::size_t, std::string>> dragged;
    SortableList list("todo", {"A", "B", "C"});
    list.onItemDrag([&dragged](std::size_t index, const std::string& value) { dragged.emplace_back(index, value); });

    scoped.router.dispatch("todo-item-0", "drag", "10,20");
    scoped.router.dispatch("todo-item-2", "drag", "10,120");

    REQUIRE(dragged.size() == 2);
    CHECK(dragged[0].first == 0);
    CHECK(dragged[0].second == "10,20");
    CHECK(dragged[1].first == 2);
    CHECK(dragged[1].second == "10,120");
}

TEST_CASE("SortableList: onItemDragStart()/onItemDrag()/onItemDragEnd() are independent per item",
          "[widgets][sortablelist][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::optional<std::size_t> started, ended;
    SortableList list("todo", {"A", "B"});
    list.onItemDragStart([&started](std::size_t index, const std::string&) { started = index; });
    list.onItemDragEnd([&ended](std::size_t index, const std::string&) { ended = index; });

    scoped.router.dispatch("todo-item-1", "dragstart", "5,5");
    REQUIRE(started.has_value());
    CHECK(*started == 1);
    CHECK_FALSE(ended.has_value());

    scoped.router.dispatch("todo-item-0", "dragend", "5,60");
    REQUIRE(ended.has_value());
    CHECK(*ended == 0);
}

TEST_CASE("SortableList: a re-registration reflecting a shrunk item list only wires handlers for "
          "items that still exist",
          "[widgets][sortablelist][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    SortableList list("todo", {"A", "B", "C"});
    int calls = 0;
    list.setItems({"A"}); // shrink before registering, same as a real re-render would
    list.onItemDragEnd([&calls](std::size_t, const std::string&) { ++calls; });

    scoped.router.dispatch("todo-item-0", "dragend", "0,0");
    CHECK(calls == 1);
    // No handler exists for an index beyond the now-shrunk list -- dispatch is simply a no-op.
    scoped.router.dispatch("todo-item-2", "dragend", "0,0");
    CHECK(calls == 1);
}
