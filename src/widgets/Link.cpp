//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Link.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    Link::Link(std::string id, std::string text, std::string href)
        : id(std::move(id)), text(std::move(text)), href(std::move(href)) {}

    Link::~Link() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Link::build() const {
        const std::string hrefAttr = " href=\"" + lumina::core::escapeHtml(href) + "\"";
        return detail::buildLeafElement(id, "a", "lumina-link", "", visualStyle, customAttributes,
                                         lumina::core::escapeHtml(text), hrefAttr);
    }
} // widgets
// lumina
