//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Divider.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    Divider::Divider(std::string id) : id(std::move(id)) {}

    Divider::~Divider() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Divider::build() const {
        return detail::buildLeafElement(id, "div", "lumina-divider", "height:1px;width:100%;", visualStyle,
                                         customAttributes, "");
    }
} // widgets
// lumina
