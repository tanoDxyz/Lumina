//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Badge.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Badge::Badge(std::string id, std::string text) : id(std::move(id)), text(std::move(text)) {}

    Badge::~Badge() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Badge::build() const {
        std::string html = "<span id=\"" + id +
                            "\" class=\"lumina-badge\" style=\"display:inline-block;border-radius:999px;padding:2px 10px;"
                            "font-size:0.75rem;line-height:1.4;" +
                            lumina::core::escapeHtml(lumina::style::toCss(visualStyle)) + "\"" +
                            customAttributes.toHtml() + ">" + lumina::core::escapeHtml(text) + "</span>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
