//
// Created by syed tanveer hussain on 08/08/2026.
//

#include "lumina/widgets/TimePicker.h"

#include "lumina/core/Builder.h"
#include "lumina/style/ColorScheme.h"

#include <utility>

namespace lumina::widgets {
    TimePicker::TimePicker(std::string id, std::string value) : id(std::move(id)), value(std::move(value)) {}

    TimePicker::~TimePicker() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode TimePicker::build() const {
        std::string html = "<input type=\"time\" id=\"" + id + "\" class=\"lumina-input\" data-lumina-event=\"change\" value=\"" +
                            lumina::core::escapeHtml(value) + "\"";
        // See DatePicker.cpp's own doc comment for why this is here --
        // same fix, same cause (the clock icon is native chrome painted
        // per the inherited color-scheme, which an app-level theme switch
        // can leave disagreeing with this field's real background).
        std::string css = lumina::style::toCss(visualStyle);
        css += lumina::style::colorSchemeFor(visualStyle.background);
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
