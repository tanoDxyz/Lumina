//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/Menu.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Menu::Menu(std::string id, std::string triggerLabel, bool open)
        : id(std::move(id)), triggerLabel(std::move(triggerLabel)), open(open) {}

    Menu::~Menu() {
        lumina::core::registerWithCurrentParent(build());
    }

    Menu& Menu::addItem(std::string itemId, std::string label) {
        items.push_back(Item{std::move(itemId), std::move(label)});
        return *this;
    }

    lumina::core::VNode Menu::build() const {
        const std::string triggerId = id + "-trigger";
        std::string triggerCss = lumina::style::toCss(visualStyle);
        std::string triggerHtml =
            "<button type=\"button\" id=\"" + triggerId + "\" class=\"lumina-button lumina-menu-trigger\" "
            "data-lumina-event=\"click\" data-lumina-target=\"" + id + "\"";
        if (!triggerCss.empty()) {
            triggerHtml += " style=\"" + lumina::core::escapeHtml(triggerCss) + "\"";
        }
        triggerHtml += customAttributes.toHtml() + ">" + lumina::core::escapeHtml(triggerLabel) + "</button>";
        lumina::core::VNode trigger(triggerId, triggerHtml);

        // Item list: present as a child (and therefore in `output`) only
        // while open -- closing removes it from the tree entirely (a
        // RemoveChildOp), the same "not hidden-but-retained" choice
        // Expansion's body makes, for the same reason: nothing about a
        // closed menu's items is ever sent to a client that hasn't opened
        // it.
        //
        // Its background/border/shadow used to be hardcoded dark rgba()
        // values regardless of page theme -- a floating dark popover reads
        // fine over the framework's own dark default, but clashes badly
        // once the page itself is light. Those three declarations now come
        // from .lumina-menu-panel (see www/index.html) instead, the same
        // themed-surface look Dialog's panel uses; only genuinely
        // structural (non-color) properties stay inline here.
        const std::string listId = id + "-list";
        lumina::core::VNode list(listId, {});
        std::string listHtml;
        if (open) {
            listHtml = "<div id=\"" + listId + "\" class=\"lumina-menu-panel\" style=\"position:absolute;top:100%;left:0;"
                       "margin-top:4px;min-width:160px;padding:4px;"
                       "display:flex;flex-direction:column;gap:2px;z-index:1000;\">";
            for (const auto& item : items) {
                listHtml += "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" +
                            id + "\" value=\"" + lumina::core::escapeHtml(item.itemId) +
                            "\" style=\"cursor:pointer;border:none;background:none;text-align:left;"
                            "font:inherit;color:inherit;padding:6px 10px;border-radius:4px;\">" +
                            lumina::core::escapeHtml(item.label) + "</button>";
            }
            listHtml += "</div>";
        }
        list.setOutput(listHtml);

        std::string html = "<div id=\"" + id + "\" class=\"lumina-menu\" style=\"position:relative;display:inline-block;\">" +
                            trigger.getOutput() + list.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.addChild(std::move(trigger));
        if (open) {
            node.addChild(std::move(list));
        }
        return node;
    }
} // widgets
// lumina
