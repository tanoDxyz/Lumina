//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Picker.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Picker::Picker(std::string id, std::vector<Option> options, std::string selectedValue)
        : id(std::move(id)), options(std::move(options)), selectedValue(std::move(selectedValue)) {}

    Picker::~Picker() {
        lumina::core::registerWithCurrentParent(build());
    }

    Picker& Picker::setSelectedValue(std::string value) {
        selectedValue = std::move(value);
        return *this;
    }

    Picker& Picker::setOptions(std::vector<Option> newOptions) {
        options = std::move(newOptions);
        return *this;
    }

    lumina::core::VNode Picker::build() const {
        std::string html = "<select id=\"" + id + "\" class=\"lumina-select\"";

        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }

        html += " data-lumina-event=\"change\"" + customAttributes.toHtml() + ">";
        for (const auto& [value, label] : options) {
            html += "<option value=\"" + lumina::core::escapeHtml(value) + "\"";
            if (value == selectedValue) {
                html += " selected";
            }
            html += ">" + lumina::core::escapeHtml(label) + "</option>";
        }
        html += "</select>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
