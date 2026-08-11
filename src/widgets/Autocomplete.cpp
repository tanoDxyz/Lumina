//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Autocomplete.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Autocomplete::Autocomplete(std::string id, std::string value, std::string placeholder)
        : id(std::move(id)), value(std::move(value)), placeholder(std::move(placeholder)) {}

    Autocomplete::~Autocomplete() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Autocomplete::build() const {
        const std::string inputId = id + "-input";
        const std::string css = lumina::style::toCss(visualStyle);
        std::string inputHtml =
            "<input type=\"text\" id=\"" + inputId + "\" class=\"lumina-input lumina-autocomplete-input\" "
            "data-lumina-event=\"input\" data-lumina-target=\"" + id + "\" value=\"" +
            lumina::core::escapeHtml(value) + "\"";
        if (!placeholder.empty()) {
            inputHtml += " placeholder=\"" + lumina::core::escapeHtml(placeholder) + "\"";
        }
        if (!css.empty()) {
            inputHtml += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        inputHtml += customAttributes.toHtml() + ">";
        lumina::core::VNode inputNode(inputId, std::move(inputHtml));
        // Same value-patch-in-place opt-in as TextInput -- keeps focus
        // intact while the dropdown re-renders on every keystroke.
        inputNode.setOwnStyle(css);
        inputNode.setOwnAttributes(customAttributes.getEntries());
        inputNode.setOwnValue(value);

        // Dropdown is a child only while there's something to show --
        // closing it removes it from the tree entirely rather than
        // hiding it, so nothing is sent for a dropdown with no suggestions.
        const std::string listId = id + "-list";
        lumina::core::VNode listNode(listId, {});
        const bool open = !suggestions.empty();
        std::string listHtml;
        if (open) {
            listHtml = "<div id=\"" + listId + "\" class=\"lumina-menu-panel\" style=\"position:absolute;top:100%;"
                       "left:0;right:0;margin-top:4px;padding:4px;display:flex;flex-direction:column;gap:2px;"
                       "z-index:1000;\">";
            for (const auto& suggestion : suggestions) {
                listHtml += "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                            "-select\" value=\"" + lumina::core::escapeHtml(suggestion) +
                            "\" style=\"cursor:pointer;border:none;background:none;text-align:left;"
                            "font:inherit;color:inherit;padding:6px 10px;border-radius:4px;width:100%;\">" +
                            lumina::core::escapeHtml(suggestion) + "</button>";
            }
            listHtml += "</div>";
        }
        listNode.setOutput(listHtml);

        std::string html = "<div id=\"" + id + "\" class=\"lumina-autocomplete\" "
                            "style=\"position:relative;display:inline-block;\">" +
                            inputNode.getOutput() + listNode.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.addChild(std::move(inputNode));
        if (open) {
            node.addChild(std::move(listNode));
        }
        return node;
    }
} // widgets
// lumina
