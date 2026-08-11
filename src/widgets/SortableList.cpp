//
// Created by syed tanveer hussain on 11/08/2026.
//

#include "lumina/widgets/SortableList.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <format>
#include <utility>

namespace lumina::widgets {
    SortableList::SortableList(std::string id, std::vector<std::string> items, float itemHeightPx)
        : id(std::move(id)), items(std::move(items)), itemHeightPx(itemHeightPx) {}

    SortableList::~SortableList() {
        lumina::core::registerWithCurrentParent(build());
    }

    std::size_t SortableList::indexForPosition(double positionY, float itemHeightPx, std::size_t itemCount) {
        if (itemCount == 0) return 0;
        if (itemHeightPx <= 0.0f) return 0;
        const auto raw = static_cast<long long>(positionY / itemHeightPx);
        const long long clamped = std::clamp<long long>(raw, 0, static_cast<long long>(itemCount) - 1);
        return static_cast<std::size_t>(clamped);
    }

    void SortableList::registerPerItem(const std::string& eventName,
                                        std::function<void(std::size_t, const std::string&)> handler) const {
        // Shared std::function, not one copy per item -- each per-item
        // lambda just forwards its captured index, so cloning the
        // handler N times would be wasted.
        auto shared = std::make_shared<std::function<void(std::size_t, const std::string&)>>(std::move(handler));
        for (std::size_t i = 0; i < items.size(); ++i) {
            lumina::core::registerHandlerWithCurrentEventRouter(
                std::format("{}-item-{}", id, i), eventName,
                [shared, i](const std::string& value) { (*shared)(i, value); });
        }
    }

    lumina::core::VNode SortableList::build() const {
        std::string itemsHtml;
        std::vector<lumina::core::VNode> itemNodes;
        itemNodes.reserve(items.size());

        for (std::size_t i = 0; i < items.size(); ++i) {
            const std::string itemId = std::format("{}-item-{}", id, i);
            const bool highlighted = dragOverIndex.has_value() && *dragOverIndex == i;
            const std::string rowCss = std::format(
                "display:flex;align-items:center;gap:8px;height:{}px;box-sizing:border-box;"
                "border-top:2px solid {};",
                itemHeightPx, highlighted ? "var(--lumina-primary)" : "transparent");
            std::string html =
                "<div id=\"" + itemId + "\" class=\"lumina-sortablelist-item\" style=\"" +
                lumina::core::escapeHtml(rowCss) + "\">" +
                "<span data-lumina-drag=\"1\" data-lumina-drag-relative-to=\"" + id + "\" data-lumina-target=\"" +
                itemId +
                "\" style=\"cursor:grab;touch-action:none;user-select:none;line-height:1;"
                "color:var(--lumina-text-muted);\">&#10241;&#10241;</span>"
                "<span>" + lumina::core::escapeHtml(items[i]) + "</span></div>";
            lumina::core::VNode itemNode(itemId, std::move(html));
            itemsHtml += itemNode.getOutput();
            itemNodes.push_back(std::move(itemNode));
        }

        const std::string css = "display:flex;flex-direction:column;position:relative;" + lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-sortablelist\" style=\"" +
                            lumina::core::escapeHtml(css) + "\"" + customAttributes.toHtml() + ">" + itemsHtml +
                            "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        for (auto& itemNode : itemNodes) {
            node.addChild(std::move(itemNode));
        }
        return node;
    }
} // widgets
// lumina
