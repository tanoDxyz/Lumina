//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_LISTVIEW_H
#define PROJECT_LISTVIEW_H
#include <functional>
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A virtualized, fixed-row-height list -- the RecyclerView idea:
    // however many logical items exist (`itemCount` can be in the
    // thousands or more), only a small, fixed-size pool of "slot" DOM
    // nodes -- enough to cover the viewport plus a small overscan buffer,
    // never the full item count -- is ever built, diffed, or sent to the
    // client. Scrolling doesn't add or remove slot nodes; it re-positions
    // and re-populates the existing ones, the same "same view, new
    // binding" idea RecyclerView's ViewHolder recycling is built on.
    //
    // @par What actually gets recycled
    // Each slot's own wrapper <div> (position + fixed height) is the unit
    // that persists across scrolling -- it's never removed from the tree,
    // only repositioned (a cheap SetStyleOp) and rebound to whatever item
    // index currently maps to it. The *item content* underneath, built
    // fresh by `itemBuilder` for whatever index that slot currently holds,
    // keeps whatever id the builder gives it -- if that id differs between
    // two items (the normal case), the diff engine still has to
    // Remove/AddChildOp that inner content when a slot's item changes,
    // rather than patching it in place. What's bounded either way is DOM
    // node *count* (always O(visible slots), never O(itemCount)) and
    // render/diff/network cost per scroll step -- see this class's design
    // notes in the project's build log for the full throughput analysis.
    // The remaining cost is per-scroll-step *latency*: revealing a new row
    // needs a server round trip (there's no client-side cache of nearby
    // item data -- Lumina keeps all data ownership server-side on
    // purpose), which is what setScrollOffset()'s caller is expected to
    // debounce -- see main.cpp's wiring and www/index.html's scroll
    // reporting for the concrete debounce this widget assumes exists
    // upstream of it.
    class ListView {
        public:
            // Called with an item's index (0-based, < itemCount) to build
            // that item's content fresh -- only ever called for indices
            // currently within the visible-plus-overscan window, never for
            // the full item count.
            using ItemBuilder = std::function<lumina::core::VNode(int index)>;

            ListView(std::string id, int itemCount, float itemHeightPx, float viewportHeightPx);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~ListView();

            ListView& setItemBuilder(ItemBuilder builder);
            ListView& setItemCount(int newCount) { itemCount = newCount; return *this; }

            // The scroll position (in px) this render should reflect --
            // determines which slice of `itemCount` items is currently
            // visible. Caller-driven, same shape as Responsive's `device`
            // parameter to build(device): this widget holds no scroll
            // state of its own, it just renders whatever offset it's told.
            ListView& setScrollOffset(float offsetPx) { scrollOffset = offsetPx; return *this; }
            float getScrollOffset() const { return scrollOffset; }

            // This list's own visual properties -- background, border,
            // corner radius, ... applied to the outer scroll container.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            int itemCount;
            float itemHeightPx;
            float viewportHeightPx;
            float scrollOffset = 0.0f;
            ItemBuilder itemBuilder;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_LISTVIEW_H
