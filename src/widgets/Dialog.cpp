//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Dialog.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Dialog::Dialog(std::string id, std::string title) : id(std::move(id)), title(std::move(title)) {}

    Dialog::~Dialog() {
        lumina::core::registerWithCurrentParent(build());
    }

    Dialog& Dialog::setContent(lumina::core::VNode newContent) {
        content = std::move(newContent);
        return *this;
    }

    lumina::core::VNode Dialog::build() const {
        const std::string panelId = id + "-panel";
        const std::string css = lumina::style::toCss(visualStyle);

        std::string panelHtml =
            "<div id=\"" + panelId + "\" class=\"lumina-dialog-panel\" style=\"min-width:280px;max-width:90vw;" + "border-radius:8px;padding:20px;" +
            lumina::core::escapeHtml(css) + "\"" + customAttributes.toHtml() + ">"
            "<div style=\"display:flex;justify-content:space-between;align-items:center;gap:16px;margin-bottom:12px;\">"
            "<strong>" + lumina::core::escapeHtml(title) + "</strong>"
            "<button type=\"button\" id=\"" + id + "-close\" data-lumina-event=\"click\" "
            "data-lumina-target=\"" + id + "\" style=\"cursor:pointer;border:none;background:none;"
            "font:inherit;color:inherit;font-size:1.2rem;line-height:1;\">&times;</button>"
            "</div>";
        if (content) {
            panelHtml += content->getOutput();
        }
        panelHtml += "</div>";

        lumina::core::VNode panel(panelId, panelHtml);
        panel.setOwnStyle(css);
        panel.setOwnAttributes(customAttributes.getEntries());
        if (content) {
            panel.addChild(*content);
        }

        // Backdrop: fixed full-screen, dimmed, centers the panel. Not
        // itself clickable-to-close -- see the class doc comment for why.
        std::string html =
            "<div id=\"" + id + "\" style=\"position:fixed;inset:0;background:rgba(0,0,0,0.5);"
            "display:flex;align-items:center;justify-content:center;z-index:1000;\">" +
            panel.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.addChild(std::move(panel));
        return node;
    }
} // widgets
// lumina
