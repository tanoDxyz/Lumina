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
            // Buffer rows on *both* edges of the viewport, not just the
            // leading one -- covers however far the actual scroll position
            // can drift from the last render the server has produced during
            // one round trip, in either scroll direction, so the visible
            // viewport doesn't scroll past the last rendered row into empty
            // space before the next update arrives. Sized together with
            // www/index.html's scroll-report throttle interval (currently
            // ~60ms): a few rows' worth of buffer covers the distance a
            // normal scroll gesture covers in that window. Still a fixed,
            // small constant -- doesn't grow with itemCount.
            constexpr int overscanBefore = 4;
            constexpr int overscanAfter = 4;
            const int visibleRows = static_cast<int>(std::ceil(viewportHeightPx / itemHeightPx));
            const int slotCount = visibleRows + overscanBefore + overscanAfter;
            // Clamped to >= 0 so the modulo mapping below is always well-
            // defined -- a real browser's scrollTop never goes negative, but
            // nothing enforces that on setScrollOffset()'s input.
            const int firstVisibleIndex =
                std::max(0, static_cast<int>(std::floor(scrollOffset / itemHeightPx)));
            const int windowStart = std::max(0, firstVisibleIndex - overscanBefore);

            // The spacer's height is what gives the native scrollbar its
            // correct range/feel -- it's the only thing in the DOM whose size
            // reflects the full item count; nothing else here scales with it.
            const float totalHeight = static_cast<float>(itemCount) * itemHeightPx;

            const std::string spacerId = id + "-spacer";
            const std::string spacerCss = std::format("position:relative;height:{}px;", totalHeight);
            lumina::core::VNode spacer(spacerId, {});
            std::string spacerHtml = "<div id=\"" + spacerId + "\" style=\"" + spacerCss + "\">";

            for (int i = 0; i < slotCount; ++i) {
                const int itemIndex = windowStart + i;
                // Circular slot assignment: an item index always maps to the
                // same physical slot regardless of scroll position (a range of
                // slotCount consecutive itemIndex values covers every residue
                // mod slotCount exactly once, so every slot id still gets
                // built exactly once per render). A one-row scroll then only
                // ever changes the ONE slot whose item just scrolled out of
                // range -- every other slot keeps its existing content
                // untouched. Sequential assignment (slot == i) would instead
                // reshuffle every slot's item on every scroll step, and worse,
                // could let the same item id appear under two different slot
                // parents in the same diff (scrolling up moves an item to a
                // numerically earlier, earlier-visited slot) -- an Add-before-
                // Remove ordering hazard for that id, since patches address
                // elements via getElementById() rather than a parent-scoped
                // lookup, and duplicate ids resolve unpredictably.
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
                // Recycled but currently out of range (scrolled past either
                // end, or no builder configured) -- an empty, still-positioned
                // slot, not removed from the tree, so it's ready the instant
                // it comes back into range without an Add/RemoveChildOp round
                // trip for the slot itself.

                slotHtml += "</div>";
                slotNode.setOutput(slotHtml);
                // Once a slot has a child, it's a *container* to the diff
                // engine -- which only ever patches a container's own
                // `top`/height via a SetStyleOp keyed off ownStyle, never via
                // the leaf SetOutputOp path (see Diff.cpp's container branch).
                // Skipping this for a filled slot would mean a recycled slot's
                // position silently never updates again after its first
                // render with content -- exactly the bug this line exists to
                // avoid. Harmless to set on an empty (leaf) slot too: the leaf
                // branch returns before ever consulting ownStyle.
                slotNode.setOwnStyle(slotCss);
                spacerHtml += slotHtml;
                spacer.addChild(std::move(slotNode));
            }

            spacerHtml += "</div>";
            spacer.setOutput(spacerHtml);
            spacer.setOwnStyle(spacerCss);

            // overscroll-behavior:contain -- without it, scrolling past the
            // top/bottom of this list (or overshooting on a fast trackpad
            // flick) triggers the browser's native elastic bounce/rubber-band
            // effect, which visually stretches this element's own rendered
            // box beyond its declared height for the duration of the bounce.
            // That's the browser's scroll physics, not this element's CSS
            // height actually changing -- but it looks exactly like "the list
            // box itself is growing and shrinking," which is genuinely
            // confusing on a fixed-height virtualized list where the slot
            // positions assume a stable viewport. `contain` keeps the
            // over-scroll *contained to this element* (no bounce, no
            // scroll-chaining to the page behind it) without disabling
            // scrolling itself.
            std::string css = std::format(
                "overflow-y:auto;overscroll-behavior:contain;position:relative;height:{}px;",
                viewportHeightPx) +
                               lumina::style::toCss(visualStyle);

            // See this function's own doc comment (ListView.h) for what
            // this attribute does client-side. Folded into a copy of the
            // ordinary attribute set -- not a separate mechanism -- via
            // the same Attributes::set()/toHtml()/getEntries() path every
            // custom attribute goes through, so it patches through the
            // exact same setAttributes path (and, critically, the same
            // data-lumina-attr-keys bookkeeping -- see toHtml()'s own
            // comment) as any other attribute, including correctly
            // *disappearing* client-side on whatever render first omits
            // it (forceScrollTo going from set to nullopt, i.e. LogPanel
            // pausing) rather than lingering as a stale value.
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
