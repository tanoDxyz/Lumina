//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Label.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Label::Label(std::string id, std::string text) : id(std::move(id)), text(std::move(text)) {}

    Label::~Label() {
        lumina::core::registerWithCurrentParent(build());
    }

    Label& Label::setText(std::string newText) {
        text = std::move(newText);
        return *this;
    }

    lumina::core::VNode Label::build() const {
        std::string html = "<span id=\"" + id + "\" class=\"lumina-label\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + lumina::core::escapeHtml(text) + "</span>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
