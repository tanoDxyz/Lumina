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
        // A real pill/track toggle look needs ::before/::after pseudo-
        // elements, which only exist in a real stylesheet rule -- not
        // expressible through inline style, which is all Style compiles
        // to today (see Style.h's design notes). The `.lumina-switch`
        // class (see www/index.html) is exactly that generated-CSS-class
        // case, so the input itself carries no per-instance inline
        // override anymore -- `appearance:none` plus a ::before circle,
        // moved via :checked, draws the whole track/thumb from scratch.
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
