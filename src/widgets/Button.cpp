//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Button.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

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
        return detail::buildLeafElement(id, "button", "lumina-button", "", visualStyle, customAttributes,
                                         lumina::core::escapeHtml(label), " data-lumina-event=\"click\"");
    }
} // widgets
// lumina
