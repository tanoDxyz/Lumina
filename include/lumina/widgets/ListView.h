//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_LISTVIEW_H
#define PROJECT_LISTVIEW_H
#include <functional>
#include <optional>
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A virtualized, fixed-row-height list (the RecyclerView idea):
    // regardless of `itemCount`, only a small fixed pool of "slot" DOM
    // nodes -- enough for the viewport plus a small overscan buffer -- is
    // ever built, diffed, or sent to the client. Scrolling doesn't add or
    // remove slot nodes; it repositions and rebinds the existing ones.
    //
    // @par What actually gets recycled
    // Each slot's wrapper <div> (position + fixed height) persists across
    // scrolling -- never removed from the tree, only repositioned (a
    // cheap SetStyleOp) and rebound to whatever item index now maps to
    // it. The item content underneath is rebuilt fresh by `itemBuilder`
    // each time; if its id differs from the previous item's (the normal
    // case), the diff engine still has to Remove/Add that inner content
    // rather than patch it in place. Either way, DOM node count and
    // render/diff/network cost per scroll step stay O(visible slots),
    // never O(itemCount).
    //
    // The remaining cost is per-scroll-step latency: revealing a new row
    // needs a server round trip (no client-side cache of item data --
    // Lumina keeps data ownership server-side), which callers of
    // setScrollOffset() are expected to debounce (see www/index.html's
    // scroll reporting).
    class ListView {
        public:
            // Called with an item's index (0-based, < itemCount) to build
            // its content fresh -- only for indices in the visible-plus-
            // overscan window, never the full item count.
            using ItemBuilder = std::function<lumina::core::VNode(int index)>;

            ListView(std::string id, int itemCount, float itemHeightPx, float viewportHeightPx);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~ListView();

            ListView& setItemBuilder(ItemBuilder builder);
            ListView& setItemCount(int newCount) { itemCount = newCount; return *this; }

            // The scroll position (px) this render should reflect --
            // determines which slice of `itemCount` items is visible.
            // Caller-driven: this widget holds no scroll state of its
            // own, it just renders whatever offset it's told.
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

    // Implementation detail shared with LogPanel -- not part of the
    // public API. A widget that wants to compose ListView's
    // virtualization internally can't just construct a local ListView
    // and call build() on it -- ~ListView() unconditionally self-
    // registers its output with whatever BuilderScope is active, which
    // would double-register. This free function builds the same markup
    // as ListView::build() with no owning object whose destructor could
    // fire.
    namespace detail {
        // @param forceScrollTo When set, the rendered container carries a
        //        `data-lumina-scroll-to` attribute at this value -- the
        //        client (see www/index.html's applyPendingScrollTargets())
        //        sets the real element's `.scrollTop` to match after
        //        patching, letting the server drive scroll position (e.g.
        //        LogPanel pinning to the newest line). Unlike
        //        `scrollOffset`, which only controls which items get
        //        built, this controls where the scrollbar sits.
        //        std::nullopt (the default) omits the attribute, leaving
        //        the reader's scroll position untouched.
        lumina::core::VNode buildListView(
            const std::string& id, int itemCount, float itemHeightPx, float viewportHeightPx,
            float scrollOffset, const ListView::ItemBuilder& itemBuilder,
            const lumina::style::Style& visualStyle, const lumina::style::Attributes& customAttributes,
            std::optional<float> forceScrollTo = std::nullopt);
    } // namespace detail
} // widgets
// lumina

#endif //PROJECT_LISTVIEW_H
