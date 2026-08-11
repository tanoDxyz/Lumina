//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/ListView.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace lumina::widgets {
    namespace detail {
        lumina::core::VNode buildListView(
            const std::string& id, int itemCount, float itemHeightPx, float viewportHeightPx,
            float scrollOffset, const ListView::ItemBuilder& itemBuilder,
            const lumina::style::Style& visualStyle, const lumina::style::Attributes& customAttributes,
            std::optional<float> forceScrollTo) {
            // Buffer rows on both edges of the viewport -- covers how far
            // scroll position can drift during one round trip before the
            // next render arrives. Sized against www/index.html's ~60ms
            // scroll-report throttle. Fixed, doesn't grow with itemCount.
            constexpr int overscanBefore = 4;
            constexpr int overscanAfter = 4;
            // Guards divide-by-zero / UB below if itemHeightPx is <= 0 --
            // same guard SortableList::indexForPosition() and
            // Splitter::ratioForPosition() use for their own per-pixel math.
            itemHeightPx = std::max(itemHeightPx, 1.0f);
            const int visibleRows = static_cast<int>(std::ceil(viewportHeightPx / itemHeightPx));
            // At least 1: `itemIndex % slotCount` below is UB for a
            // zero/negative modulus, which a negative viewportHeightPx
            // could otherwise produce via visibleRows.
            const int slotCount = std::max(1, visibleRows + overscanBefore + overscanAfter);
            // Clamped to >= 0 -- scrollTop never goes negative in
            // practice, but nothing enforces that on setScrollOffset()'s
            // input.
            const int firstVisibleIndex =
                std::max(0, static_cast<int>(std::floor(scrollOffset / itemHeightPx)));
            const int windowStart = std::max(0, firstVisibleIndex - overscanBefore);

            // The spacer's height gives the native scrollbar its correct
            // range -- the only thing here whose size reflects the full
            // item count.
            const float totalHeight = static_cast<float>(itemCount) * itemHeightPx;

            const std::string spacerId = id + "-spacer";
            const std::string spacerCss = std::format("position:relative;height:{}px;", totalHeight);
            lumina::core::VNode spacer(spacerId, {});
            std::string spacerHtml = "<div id=\"" + spacerId + "\" style=\"" + spacerCss + "\">";

            for (int i = 0; i < slotCount; ++i) {
                const int itemIndex = windowStart + i;
                // Circular slot assignment: itemIndex % slotCount maps an
                // item to the same physical slot regardless of scroll
                // position, so a one-row scroll only touches the one slot
                // whose item just scrolled out of range -- every other
                // slot keeps its content untouched. Sequential assignment
                // (slot == i) would instead reshuffle every slot on every
                // scroll step, and could let the same item id appear under
                // two slot parents in one diff -- an Add-before-Remove
                // hazard, since patches address elements via
                // getElementById() and duplicate ids resolve
                // unpredictably.
                const int slot = itemIndex % slotCount;
                const std::string slotId = id + "-slot-" + std::to_string(slot);
                const bool hasItem = itemIndex < itemCount && itemBuilder;

                lumina::core::VNode slotNode(slotId, {});
                std::string slotCss = std::format(
                    "position:absolute;top:{}px;left:0;right:0;height:{}px;overflow:hidden;",
                    hasItem ? static_cast<float>(itemIndex) * itemHeightPx : 0.0f, itemHeightPx);
                std::string slotHtml =
                    "<div id=\"" + slotId + "\" style=\"" + lumina::core::escapeHtml(slotCss) + "\">";

                if (hasItem) {
                    lumina::core::VNode itemContent = itemBuilder(itemIndex);
                    slotHtml += itemContent.getOutput();
                    slotNode.addChild(std::move(itemContent));
                }
                // Out of range (past either end, or no builder set): an
                // empty, still-positioned slot, ready the instant it comes
                // back into range with no Add/Remove round trip.

                slotHtml += "</div>";
                slotNode.setOutput(slotHtml);
                // A slot with a child is a *container* to the diff engine,
                // which patches a container's top/height only via
                // SetStyleOp keyed off ownStyle, never the leaf
                // SetOutputOp path. Skipping this would mean a recycled
                // slot's position stops updating after its first render.
                // Harmless on an empty slot too -- the leaf branch never
                // consults ownStyle.
                slotNode.setOwnStyle(slotCss);
                spacerHtml += slotHtml;
                spacer.addChild(std::move(slotNode));
            }

            spacerHtml += "</div>";
            spacer.setOutput(spacerHtml);
            spacer.setOwnStyle(spacerCss);

            // overscroll-behavior:contain -- without it, scrolling past the
            // top/bottom (or a fast trackpad flick) triggers the browser's
            // native elastic bounce, which visually stretches this
            // element beyond its declared height. That's scroll physics,
            // not the CSS height changing, but it looks like the list box
            // itself growing/shrinking -- confusing on a fixed-height
            // virtualized list. `contain` keeps the bounce contained to
            // this element without disabling scrolling.
            std::string css = std::format(
                "overflow-y:auto;overscroll-behavior:contain;position:relative;height:{}px;",
                viewportHeightPx) +
                               lumina::style::toCss(visualStyle);

            // See ListView.h for what this attribute does client-side.
            // Folded into a copy of the ordinary attributes -- not a
            // separate mechanism -- so it goes through the same
            // setAttributes/data-lumina-attr-keys path as any other
            // attribute, including correctly disappearing client-side
            // once a render omits it (e.g. LogPanel pausing).
            lumina::style::Attributes renderedAttributes = customAttributes;
            if (forceScrollTo) {
                renderedAttributes.set("data-lumina-scroll-to", std::format("{}", *forceScrollTo));
            }

            std::string html = "<div id=\"" + id + "\" class=\"lumina-listview\" data-lumina-scroll=\"true\" style=\"" +
                                lumina::core::escapeHtml(css) + "\"" + renderedAttributes.toHtml() + ">" +
                                spacer.getOutput() + "</div>";

            lumina::core::VNode node(id, std::move(html));
            node.setOwnStyle(css);
            node.setOwnAttributes(renderedAttributes.getEntries());
            node.addChild(std::move(spacer));
            return node;
        }
    } // namespace detail

    ListView::ListView(std::string id, int itemCount, float itemHeightPx, float viewportHeightPx)
        : id(std::move(id)), itemCount(itemCount), itemHeightPx(itemHeightPx),
          viewportHeightPx(viewportHeightPx) {}

    ListView::~ListView() {
        lumina::core::registerWithCurrentParent(build());
    }

    ListView& ListView::setItemBuilder(ItemBuilder builder) {
        itemBuilder = std::move(builder);
        return *this;
    }

    lumina::core::VNode ListView::build() const {
        return detail::buildListView(id, itemCount, itemHeightPx, viewportHeightPx, scrollOffset,
                                      itemBuilder, visualStyle, customAttributes);
    }
} // widgets
// lumina
