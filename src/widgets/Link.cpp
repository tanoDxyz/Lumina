//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Link.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Link::Link(std::string id, std::string text, std::string href)
        : id(std::move(id)), text(std::move(text)), href(std::move(href)) {}

    Link::~Link() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Link::build() const {
        std::string html = "<a id=\"" + id + "\" class=\"lumina-link\" href=\"" + lumina::core::escapeHtml(href) + "\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + lumina::core::escapeHtml(text) + "</a>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
