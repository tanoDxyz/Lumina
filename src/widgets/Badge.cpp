//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Badge.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    Badge::Badge(std::string id, std::string text) : id(std::move(id)), text(std::move(text)) {}

    Badge::~Badge() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Badge::build() const {
        return detail::buildLeafElement(
            id, "span", "lumina-badge",
            "display:inline-block;border-radius:999px;padding:2px 10px;font-size:0.75rem;line-height:1.4;",
            visualStyle, customAttributes, lumina::core::escapeHtml(text));
    }
} // widgets
// lumina
