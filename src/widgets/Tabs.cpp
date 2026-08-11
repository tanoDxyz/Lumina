//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Tabs.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Tabs::Tabs(std::string id, std::string activeTabId)
        : id(std::move(id)), activeTabId(std::move(activeTabId)) {}

    Tabs::~Tabs() {
        lumina::core::registerWithCurrentParent(build());
    }

    Tabs& Tabs::addTab(std::string tabId, std::string label, lumina::core::VNode content) {
        tabs.push_back(Tab{std::move(tabId), std::move(label), std::move(content)});
        return *this;
    }

    lumina::core::VNode Tabs::build() const {
        // Header: one button per tab. Not individually keyed -- the whole
        // header is small and changes together on every switch, so
        // per-button keys wouldn't help.
        //
        // Active/inactive look comes from the .lumina-tab-btn /
        // .lumina-tab-btn-active classes (see www/index.html), a
        // segmented-control style. Each button's inline style is just a
        // neutral reset; background, color, weight, and radius come from
        // those classes.
        std::string headerHtml = "<div id=\"" + id + "-header\" class=\"lumina-tabs-header\">";
        for (const auto& tab : tabs) {
            const bool active = tab.tabId == activeTabId;
            const std::string btnClass = active ? "lumina-tab-btn lumina-tab-btn-active" : "lumina-tab-btn";
            headerHtml += "<button type=\"button\" class=\"" + btnClass + "\" value=\"" +
                           lumina::core::escapeHtml(tab.tabId) +
                           "\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                           "\" style=\"cursor:pointer;border:none;font:inherit;\">" +
                           lumina::core::escapeHtml(tab.label) + "</button>";
        }
        headerHtml += "</div>";
        lumina::core::VNode header(id + "-header", headerHtml);

        // Panel: wraps the active tab's content. Its own id never changes
        // -- only its child does -- so a switch diffs as one
        // RemoveChildOp + one AddChildOp scoped to the panel, not a
        // full-widget replace.
        const std::string panelId = id + "-panel";
        lumina::core::VNode panel(panelId, {});
        std::string panelHtml = "<div id=\"" + panelId + "\" style=\"padding-top:8px;\">";
        for (const auto& tab : tabs) {
            if (tab.tabId == activeTabId) {
                panelHtml += tab.content.getOutput();
                panel.addChild(tab.content);
                break;
            }
        }
        panelHtml += "</div>";
        panel.setOutput(panelHtml);

        const std::string css = lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-tabs\"";
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + header.getOutput() + panel.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.addChild(std::move(header));
        node.addChild(std::move(panel));
        return node;
    }
} // widgets
// lumina
