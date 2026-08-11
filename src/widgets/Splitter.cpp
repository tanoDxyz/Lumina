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
        // Guards against a degenerate (zero-size) container, same as
        // Chart.cpp's maxValueOf().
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

        // Each pane gets its own stable-id wrapper, not raw pane content
        // added directly -- gives the diff engine a stable key for this
        // pane's slot independent of its content.
        //
        // Each wrapper calls setOwnStyle() because it has a child: a
        // container (unlike a leaf) only patches style/attributes it
        // explicitly opts into via setOwnStyle()/setOwnAttributes().
        // Skipping this shipped as a real bug once -- the ratio updated
        // but neither pane actually resized, since the diff engine was
        // never told the wrapper's width had changed.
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

        // Handle: a narrow strip, centered on the split point, reporting
        // drag events against the splitter's own id via
        // data-lumina-target (shared-target pattern, like Tree's chevron).
        //
        // data-lumina-drag-relative-to points at the splitter's outer id,
        // not the handle's -- the handle's position shifts every render,
        // the container's doesn't. A leaf (no addChild()), so its changed
        // position is picked up automatically; no setOwnStyle() needed.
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

        // The outer node is a container too (three children) -- same
        // setOwnStyle()/setOwnAttributes() opt-in, in case style()/
        // attributes() change across renders.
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
