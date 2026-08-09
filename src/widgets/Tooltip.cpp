//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/Tooltip.h"

#include <utility>

namespace lumina::widgets {
    Tooltip::Tooltip(std::string id, std::string text) : id(std::move(id)), text(std::move(text)) {}

    lumina::core::VNode Tooltip::wrap(lumina::core::VNode content) const {
        std::string labelCss = "background-color:rgba(20,20,20,0.95);color:#fff;padding:4px 8px;"
                                "border-radius:4px;font-size:0.8rem;" +
                                lumina::style::toCss(visualStyle);
        const std::string labelHtml = "<span class=\"lumina-tooltip-label\" style=\"" +
                                       lumina::core::escapeHtml(labelCss) + "\">" +
                                       lumina::core::escapeHtml(text) + "</span>";

        std::string html = "<span id=\"" + id + "\" class=\"lumina-tooltip-wrap\"" +
                            customAttributes.toHtml() + ">" + content.getOutput() + labelHtml + "</span>";

        lumina::core::VNode node(id, std::move(html));
        node.addChild(std::move(content));
        return node;
    }
} // widgets
// lumina
