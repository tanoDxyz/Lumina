//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Expansion.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Expansion::Expansion(std::string id, std::string title, bool expanded)
        : id(std::move(id)), title(std::move(title)), expanded(expanded) {}

    Expansion::~Expansion() {
        lumina::core::registerWithCurrentParent(build());
    }

    Expansion& Expansion::setContent(lumina::core::VNode newContent) {
        content = std::move(newContent);
        return *this;
    }

    lumina::core::VNode Expansion::build() const {
        // Chevron is a plain Unicode character rotated via CSS transform,
        // not an icon font/SVG -- no external asset dependency.
        std::string headerHtml =
            "<button type=\"button\" id=\"" + id + "-header\" class=\"lumina-expansion-header\" data-lumina-event=\"click\" "
            "data-lumina-target=\"" + id + "\" style=\"display:flex;align-items:center;gap:8px;"
            "width:100%;text-align:left;cursor:pointer;font:inherit;"
            "color:inherit;padding:10px 12px;\">"
            "<span style=\"display:inline-block;transition:transform 0.15s;transform:rotate(" +
            std::string(expanded ? "90deg" : "0deg") + ");\">&#9656;</span>" +
            lumina::core::escapeHtml(title) + "</button>";
        lumina::core::VNode header(id + "-header", headerHtml);

        // Body: present as a child only while expanded -- collapsing
        // removes it entirely (a RemoveChildOp), not hidden via CSS.
        const std::string bodyId = id + "-body";
        lumina::core::VNode body(bodyId, {});
        std::string bodyHtml;
        const bool hasBody = expanded && content.has_value();
        if (hasBody) {
            bodyHtml = "<div id=\"" + bodyId + "\" style=\"padding:8px 0 8px 24px;\">" +
                       content->getOutput() + "</div>";
            body.addChild(*content);
        }
        body.setOutput(bodyHtml);

        const std::string css = lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-expansion\"";
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + header.getOutput() + body.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.addChild(std::move(header));
        if (hasBody) {
            node.addChild(std::move(body));
        }
        return node;
    }
} // widgets
// lumina
