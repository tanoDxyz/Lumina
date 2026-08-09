//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Button.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Button::Button(std::string id, std::string label)
        : id(std::move(id)), label(std::move(label)) {}

    Button::~Button() {
        lumina::core::registerWithCurrentParent(build());
    }

    Button& Button::setLabel(std::string newLabel) {
        label = std::move(newLabel);
        return *this;
    }

    lumina::core::VNode Button::build() const {
        std::string html = "<button id=\"" + id + "\" class=\"lumina-button\"";

        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            // escapeHtml turns '"' into &quot;, which is exactly what's
            // needed to embed arbitrary CSS text safely inside this
            // double-quoted HTML attribute.
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }

        html += " data-lumina-event=\"click\"" + customAttributes.toHtml() + ">" +
                lumina::core::escapeHtml(label) + "</button>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
