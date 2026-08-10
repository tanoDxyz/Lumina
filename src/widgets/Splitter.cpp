//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Splitter.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <format>
#include <utility>

namespace lumina::widgets {
    Splitter::Splitter(std::string id, double ratio, float widthPx, float heightPx, Orientation orientation,
                        double minRatio, double maxRatio)
        : id(std::move(id)), ratio(ratio), widthPx(widthPx), heightPx(heightPx), orientation(orientation),
          minRatio(minRatio), maxRatio(maxRatio) {}

    Splitter::~Splitter() {
        lumina::core::registerWithCurrentParent(build());
    }

    double Splitter::ratioForPosition(double positionAlongAxis, float containerSizePx, double minRatio,
                                       double maxRatio) {
        // Floored the same way Chart.cpp's own maxValueOf() avoids a
        // divide-by-zero for a degenerate (zero-size) container.
        if (containerSizePx <= 0.0f) {
            return std::clamp((minRatio + maxRatio) / 2.0, minRatio, maxRatio);
        }
        return std::clamp(positionAlongAxis / containerSizePx, minRatio, maxRatio);
    }

    lumina::core::VNode Splitter::build() const {
        const double clampedRatio = std::clamp(ratio, minRatio, maxRatio);
        const bool horizontal = orientation == Orientation::Horizontal;
        const float splitAxisSize = horizontal ? widthPx : heightPx;
        const float splitPointPx = static_cast<float>(clampedRatio) * splitAxisSize;

        // Each pane gets its own stable-id wrapper (not the raw pane
        // content added directly) -- same "wrap a child VNode in a keyed
        // container" shape Expansion's own body wrapper takes, so the
        // diff engine has a stable key for *this pane's own slot*
        // independent of whatever content currently lives inside it.
        //
        // Each wrapper calls setOwnStyle() -- required because it also
        // has a child (see addChild() below): per Diff.cpp's own leaf/
        // container split, only a *leaf* (no children) gets its changed
        // inline style picked up automatically via a wholesale
        // SetOutputOp; a *container* only patches the specific things it
        // explicitly opts into via setOwnStyle()/setOwnAttributes(),
        // otherwise its own style is simply never revisited on a later
        // render. Skipping this was a real bug this shipped with once
        // already: the ratio updated correctly (visible via whatever
        // Label an app shows alongside this widget), but neither pane
        // actually resized, because nothing ever told the diff engine
        // this wrapper's own `width` had changed.
        const std::string firstId = id + "-first";
        const std::string firstCss =
            horizontal ? std::format("width:{}px;height:100%;overflow:auto;box-sizing:border-box;", splitPointPx)
                       : std::format("width:100%;height:{}px;overflow:auto;box-sizing:border-box;", splitPointPx);
        lumina::core::VNode firstWrapper(
            firstId, "<div id=\"" + firstId + "\" style=\"" + lumina::core::escapeHtml(firstCss) + "\">" +
                         firstPane.getOutput() + "</div>");
        firstWrapper.setOwnStyle(firstCss);
        firstWrapper.addChild(firstPane);

        const std::string secondId = id + "-second";
        const float secondAxisSize = splitAxisSize - splitPointPx;
        const std::string secondCss =
            horizontal
                ? std::format("width:{}px;height:100%;overflow:auto;box-sizing:border-box;", secondAxisSize)
                : std::format("width:100%;height:{}px;overflow:auto;box-sizing:border-box;", secondAxisSize);
        lumina::core::VNode secondWrapper(
            secondId, "<div id=\"" + secondId + "\" style=\"" + lumina::core::escapeHtml(secondCss) + "\">" +
                          secondPane.getOutput() + "</div>");
        secondWrapper.setOwnStyle(secondCss);
        secondWrapper.addChild(secondPane);

        // Handle: a narrow strip, its own separate element (not the
        // whole splitter draggable -- see this class's own top comment
        // for why), centered on the current split point, reporting drag
        // events against *this splitter's own id* via data-lumina-target
        // rather than its own `-handle` id -- same shared-target pattern
        // Tree's own chevron/RadioGroup's own options already use.
        //
        // data-lumina-drag-relative-to points at this splitter's own
        // *outer* id, not the handle's own -- see this class's own top
        // comment and ratioForPosition()'s own doc comment for why: the
        // handle's own position shifts every render, the outer
        // container's never does. A leaf (no addChild() call) -- its own
        // changed position is picked up automatically via the leaf
        // SetOutputOp path, no setOwnStyle() needed here the way the
        // pane wrappers above do.
        const std::string handleId = id + "-handle";
        const float handlePos = splitPointPx - kHandleSizePx / 2.0f;
        const std::string handleCss =
            horizontal
                ? std::format(
                      "position:absolute;left:{}px;top:0;width:{}px;height:100%;cursor:col-resize;"
                      "touch-action:none;background-color:var(--lumina-border);",
                      handlePos, kHandleSizePx)
                : std::format(
                      "position:absolute;top:{}px;left:0;height:{}px;width:100%;cursor:row-resize;"
                      "touch-action:none;background-color:var(--lumina-border);",
                      handlePos, kHandleSizePx);
        lumina::core::VNode handle(
            handleId, "<div id=\"" + handleId + "\" data-lumina-drag=\"1\" data-lumina-drag-relative-to=\"" + id +
                          "\" data-lumina-target=\"" + id + "\" style=\"" + lumina::core::escapeHtml(handleCss) +
                          "\"></div>");

        std::string css = "position:relative;overflow:hidden;display:flex;" +
                           std::string(horizontal ? "flex-direction:row;" : "flex-direction:column;") +
                           std::format("width:{}px;height:{}px;", widthPx, heightPx) +
                           lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-splitter\" style=\"" +
                            lumina::core::escapeHtml(css) + "\"" + customAttributes.toHtml() + ">" +
                            firstWrapper.getOutput() + handle.getOutput() + secondWrapper.getOutput() + "</div>";

        // The outer node is a container too (three children below) --
        // same setOwnStyle()/setOwnAttributes() opt-in as the pane
        // wrappers above, in case a caller's own style()/attributes()
        // ever change across renders (unusual for this widget's own
        // width/height, which are fixed at construction, but visualStyle
        // is caller-mutable like any other widget's).
        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.addChild(std::move(firstWrapper));
        node.addChild(std::move(handle));
        node.addChild(std::move(secondWrapper));
        return node;
    }
} // widgets
// lumina
