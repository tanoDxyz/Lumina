//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/GlowButton.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    GlowButton::GlowButton(std::string id, std::string label, lumina::style::Color glowColor)
        : id(std::move(id)), label(std::move(label)), glowColor(glowColor) {}

    GlowButton::~GlowButton() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode GlowButton::build() const {
        // `glowColor` becomes this button's effective `color` unless a
        // caller already set style().textColor themselves -- the glow
        // (a plain `box-shadow: ... currentColor` rule in
        // www/index.html) then just follows whichever one applies, with
        // no separate "glow color" CSS property needed at all.
        lumina::style::Style effectiveStyle = visualStyle;
        if (!effectiveStyle.textColor) {
            effectiveStyle.textColor = glowColor;
        }

        const std::string cssClass = pulsing ? "lumina-glow-button lumina-glow-button-pulse" : "lumina-glow-button";
        return detail::buildLeafElement(id, "button", cssClass, "", effectiveStyle, customAttributes,
                                         lumina::core::escapeHtml(label),
                                         " type=\"button\" data-lumina-event=\"click\"");
    }
} // widgets
// lumina
