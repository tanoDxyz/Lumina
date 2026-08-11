// SortableList: a vertical list of items, each with its own drag handle
// -- one State<ListState> (item order, plus which slot a drag is
// currently hovering), one SortableList, one Label echoing the current
// order. Like every widget example:
// runSortableListDsl()/runSortableListExplicit() build and serve the same
// app two ways, picked by main() via `--style=dsl|explicit` (default:
// dsl) through support/ExampleCli.h.
//
// Drag any item's handle up or down -- the row it would land on
// highlights live, and releasing commits the new order.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/SortableList.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::SortableList;

namespace {
    constexpr float kItemHeightPx = 44.0f;

    struct ListState {
        std::vector<std::string> items = {"Design", "Build", "Test", "Ship"};
        std::optional<std::size_t> draggingIndex;
        std::optional<std::size_t> dragOverIndex;
    };

    // SortableList never parses its own "x,y" drag payload any more than
    // Knob/Splitter do -- this is that same one-line split.
    double parseY(const std::string& value) {
        const auto commaPos = value.find(',');
        return std::stod(value.substr(commaPos + 1));
    }

    std::string describeOrder(const std::vector<std::string>& items) {
        std::ostringstream out;
        out << "Order: ";
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (i > 0) out << " -> ";
            out << items[i];
        }
        return out.str();
    }

    void handleDragStart(lumina::core::State<ListState>& listState, std::size_t index) {
        listState.update([index](ListState current) {
            current.draggingIndex = index;
            return current;
        });
    }

    // Guarded on `draggingIndex` still being set -- "drag" is throttled
    // (see www/index.html's own doc comment on the pointer-drag
    // primitive) but "dragend" never is, so a released-fast gesture's
    // trailing "drag" report can arrive *after* the "dragend" that
    // already committed the reorder and cleared this exact state. Real
    // bug this shipped with once already: without the guard, that late
    // report resurrected a highlight on an already-finished drag,
    // sitting there until the next real gesture. Since handleDragEnd()
    // always clears draggingIndex first, checking it here is enough to
    // recognize "this report is a straggler from a gesture that's
    // already over" and skip it, no new primitive needed.
    void handleDrag(lumina::core::State<ListState>& listState, const std::string& value) {
        const double y = parseY(value);
        listState.update([y](ListState current) {
            if (!current.draggingIndex.has_value()) return current;
            current.dragOverIndex = SortableList::indexForPosition(y, kItemHeightPx, current.items.size());
            return current;
        });
    }

    // The actual reorder -- entirely this example's own job, not
    // SortableList's (see SortableList.h's own top comment): move
    // whichever item started the gesture out of its old slot and back in
    // at wherever the pointer ended up.
    void handleDragEnd(lumina::core::State<ListState>& listState, const std::string& value) {
        const double y = parseY(value);
        listState.update([y](ListState current) {
            const std::size_t target = SortableList::indexForPosition(y, kItemHeightPx, current.items.size());
            if (current.draggingIndex.has_value() && *current.draggingIndex != target) {
                const std::string moved = current.items[*current.draggingIndex];
                current.items.erase(current.items.begin() + static_cast<long>(*current.draggingIndex));
                current.items.insert(current.items.begin() + static_cast<long>(target), moved);
            }
            current.draggingIndex.reset();
            current.dragOverIndex.reset();
            return current;
        });
    }

    int runSortableListDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<ListState> listState(ListState{});

        auto buildUi = [&] {
            const ListState& s = listState.get();
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("order-label", describeOrder(s.items));

                SortableList list("todo", s.items, kItemHeightPx);
                list.setDragOverIndex(s.dragOverIndex);
                list.onItemDragStart([&listState](std::size_t index, const std::string&) {
                    handleDragStart(listState, index);
                });
                list.onItemDrag(
                    [&listState](std::size_t, const std::string& value) { handleDrag(listState, value); });
                list.onItemDragEnd(
                    [&listState](std::size_t, const std::string& value) { handleDragEnd(listState, value); });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, listState);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runSortableListDsl() line for line.
    int runSortableListExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<ListState> listState(ListState{});

        auto buildUi = [&] {
            const ListState& s = listState.get();

            Label orderLabel("order-label", describeOrder(s.items));

            SortableList list("todo", s.items, kItemHeightPx);
            list.setDragOverIndex(s.dragOverIndex);
            list.onItemDragStart(
                [&listState](std::size_t index, const std::string&) { handleDragStart(listState, index); });
            list.onItemDrag([&listState](std::size_t, const std::string& value) { handleDrag(listState, value); });
            list.onItemDragEnd(
                [&listState](std::size_t, const std::string& value) { handleDragEnd(listState, value); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(orderLabel.build());
            root.addChild(list.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, listState);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSortableListDsl, runSortableListExplicit);
}
