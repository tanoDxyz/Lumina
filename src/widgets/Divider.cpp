//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Divider.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Divider::Divider(std::string id) : id(std::move(id)) {}

    Divider::~Divider() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Divider::build() const {
        std::string html = "<div id=\"" + id + "\" class=\"lumina-divider\" style=\"height:1px;width:100%;" +
                            lumina::core::escapeHtml(lumina::style::toCss(visualStyle)) + "\"" +
                            customAttributes.toHtml() + ">" + "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
