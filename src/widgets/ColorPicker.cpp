//
// Created by syed tanveer hussain on 08/08/2026.
//

#include "lumina/widgets/ColorPicker.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    ColorPicker::ColorPicker(std::string id, std::string value) : id(std::move(id)), value(std::move(value)) {}

    ColorPicker::~ColorPicker() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode ColorPicker::build() const {
        std::string html = "<input type=\"color\" id=\"" + id + "\" class=\"lumina-colorpicker\" data-lumina-event=\"change\" value=\"" +
                            lumina::core::escapeHtml(value) + "\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";
        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(value);
        return node;
    }
} // widgets
// lumina
