//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/RadioGroup.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    RadioGroup::RadioGroup(std::string id, std::vector<Option> options, std::string selectedValue)
        : id(std::move(id)), options(std::move(options)), selectedValue(std::move(selectedValue)) {}

    RadioGroup::~RadioGroup() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode RadioGroup::build() const {
        std::string html = "<div id=\"" + id + "\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";

        for (const auto& [value, label] : options) {
            html += "<label class=\"lumina-radio-option\"><input type=\"radio\" name=\"" + id +
                    "\" data-lumina-event=\"change\" data-lumina-target=\"" + id + "\" value=\"" +
                    lumina::core::escapeHtml(value) + "\"";
            if (value == selectedValue) {
                html += " checked";
            }
            html += "> " + lumina::core::escapeHtml(label) + "</label>";
        }

        html += "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
