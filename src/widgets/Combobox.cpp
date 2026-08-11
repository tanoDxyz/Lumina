//
// Created by syed tanveer hussain on 11/08/2026.
//

#include "lumina/widgets/Combobox.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Combobox::Combobox(std::string id, std::vector<std::string> options, std::string value, bool open,
                        std::string placeholder)
        : id(std::move(id)), options(std::move(options)), value(std::move(value)), open(open),
          placeholder(std::move(placeholder)) {}

    Combobox::~Combobox() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Combobox::build() const {
        // Field: same value-patch-in-place opt-in as TextInput. Reports
        // "change" against the combobox's own plain id, independent of
        // the dropdown below.
        const std::string fieldId = id + "-field";
        std::string fieldHtml =
            "<input type=\"text\" id=\"" + fieldId + "\" class=\"lumina-input lumina-combobox-field\" "
            "data-lumina-event=\"change\" data-lumina-target=\"" + id + "\" value=\"" +
            lumina::core::escapeHtml(value) + "\"";
        if (!placeholder.empty()) {
            fieldHtml += " placeholder=\"" + lumina::core::escapeHtml(placeholder) + "\"";
        }
        fieldHtml += " style=\"flex:1;border-top-right-radius:0;border-bottom-right-radius:0;\"";
        fieldHtml += customAttributes.toHtml() + ">";
        lumina::core::VNode field(fieldId, std::move(fieldHtml));
        field.setOwnAttributes(customAttributes.getEntries());
        field.setOwnValue(value);

        // Trigger: reports no value (readValue() on a <button> with no
        // value attribute is ""), same as Menu's trigger -- toggling is
        // the only thing a trigger click can mean, distinguished from an
        // option pick by that empty value.
        const std::string triggerId = id + "-trigger";
        std::string triggerHtml =
            "<button type=\"button\" id=\"" + triggerId + "\" class=\"lumina-button lumina-combobox-trigger\" "
            "data-lumina-event=\"click\" data-lumina-target=\"" + id +
            "-menu\" style=\"border-top-left-radius:0;border-bottom-left-radius:0;border-left:none;"
            "padding:8px 10px;\">&#9662;</button>";
        lumina::core::VNode trigger(triggerId, std::move(triggerHtml));

        // Option list: present as a child only while open, same as
        // Menu's item list -- not hidden-but-retained.
        const std::string listId = id + "-list";
        lumina::core::VNode list(listId, {});
        std::string listHtml;
        if (open) {
            listHtml = "<div id=\"" + listId +
                       "\" class=\"lumina-menu-panel\" style=\"position:absolute;top:100%;left:0;right:0;"
                       "margin-top:4px;padding:4px;display:flex;flex-direction:column;gap:2px;z-index:1000;\">";
            for (const auto& option : options) {
                listHtml += "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                            "-menu\" value=\"" + lumina::core::escapeHtml(option) +
                            "\" style=\"cursor:pointer;border:none;background:none;text-align:left;"
                            "font:inherit;color:inherit;padding:6px 10px;border-radius:4px;width:100%;\">" +
                            lumina::core::escapeHtml(option) + "</button>";
            }
            listHtml += "</div>";
        }
        list.setOutput(listHtml);

        const std::string css = "position:relative;display:flex;" + lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-combobox\" style=\"" +
                            lumina::core::escapeHtml(css) + "\">" + field.getOutput() + trigger.getOutput() +
                            list.getOutput() + "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.addChild(std::move(field));
        node.addChild(std::move(trigger));
        if (open) {
            node.addChild(std::move(list));
        }
        return node;
    }
} // widgets
// lumina
