//
// Created by syed tanveer hussain on 11/08/2026.
//

#ifndef PROJECT_SORTABLELIST_H
#define PROJECT_SORTABLELIST_H
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A vertical list of items, each with its own drag handle. Like
    // Tree/Timeline, this widget owns no reorder logic -- `items` is
    // whatever the caller supplies (see setItems()); turning a drag
    // gesture into a reordered list is the application's job, typically
    // via indexForPosition() in onItemDragEnd() (see
    // sortablelist_example.cpp).
    //
    // Each item has its own drag handle, targeting `id + "-item-" +
    // index` (unlike Splitter's single shared handle). Every handle
    // names this list's outer container as its drag reference frame
    // (data-lumina-drag-relative-to), since an item's own position
    // shifts as soon as a highlight or reorder re-renders the list.
    //
    // indexForPosition() is absolute, not incremental -- it needs no
    // prior state, so calling it repeatedly for the same pointer
    // position never double-counts. Safe to wire onItemDrag() and
    // onItemDragEnd() to the same handler.
    class SortableList {
        public:
            SortableList(std::string id, std::vector<std::string> items, float itemHeightPx = 44.0f);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~SortableList();

            // Replaces the item list entirely.
            SortableList& setItems(std::vector<std::string> items) {
                this->items = std::move(items);
                return *this;
            }

            // Highlights slot `index` (a border above that item) as the
            // current drop target; caller-driven, cleared via
            // std::nullopt. Typically set in onItemDrag() via
            // indexForPosition(), cleared once the reorder commits.
            SortableList& setDragOverIndex(std::optional<std::size_t> index) {
                dragOverIndex = index;
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Each registers one handler per currently rendered item,
            // forwarding the item's index and the gesture's "x,y"
            // position (relative to the outer container) into `handler`.
            // Re-registered on every build(), so this stays correct even
            // as items.size() changes across renders.
            SortableList& onItemDragStart(std::function<void(std::size_t index, const std::string& value)> handler) {
                registerPerItem("dragstart", std::move(handler));
                return *this;
            }
            SortableList& onItemDrag(std::function<void(std::size_t index, const std::string& value)> handler) {
                registerPerItem("drag", std::move(handler));
                return *this;
            }
            SortableList& onItemDragEnd(std::function<void(std::size_t index, const std::string& value)> handler) {
                registerPerItem("dragend", std::move(handler));
                return *this;
            }

            // Converts a pointer's Y position (relative to the outer
            // container) into the item slot it's over -- floor division
            // by item height, clamped to [0, itemCount - 1].
            static std::size_t indexForPosition(double positionY, float itemHeightPx, std::size_t itemCount);

            lumina::core::VNode build() const;

        private:
            void registerPerItem(const std::string& eventName,
                                  std::function<void(std::size_t, const std::string&)> handler) const;

            std::string id;
            std::vector<std::string> items;
            float itemHeightPx;
            std::optional<std::size_t> dragOverIndex;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_SORTABLELIST_H
