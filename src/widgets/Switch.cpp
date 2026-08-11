//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Switch.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Switch::Switch(std::string id, std::string label, bool checked)
        : id(std::move(id)), label(std::move(label)), checked(checked) {}

    Switch::~Switch() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Switch::build() const {
        // The pill/track look needs ::before/::after pseudo-elements,
        // which only exist in a real stylesheet rule, not inline style.
        // The `.lumina-switch` class (see www/index.html) handles this:
        // `appearance:none` plus a ::before circle, moved via :checked,
        // draws the track/thumb from scratch.
        std::string html = "<label id=\"" + id + "\" class=\"lumina-switch\" data-lumina-event=\"change\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + "><input type=\"checkbox\"";
        if (checked) {
            html += " checked";
        }
        html += "> " + lumina::core::escapeHtml(label) + "</label>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
