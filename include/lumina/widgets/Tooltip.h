//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_TOOLTIP_H
#define PROJECT_TOOLTIP_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // Wraps another widget's built VNode with a hover-revealed text label.
    // Needs no server round trip once rendered -- show/hide on hover is
    // real CSS (:hover), which can't be expressed via inline style. The
    // shared rules (`.lumina-tooltip-wrap`, `.lumina-tooltip-label`, and
    // the :hover rule) live once in www/index.html's stylesheet.
    class Tooltip {
        public:
            Tooltip(std::string id, std::string text);

            // The floating label's visual properties (background, text
            // color, padding, radius, ...). Unset properties use sensible
            // defaults.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the wrapper, not the
            // label.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Wraps `content` in a positioned container carrying this
            // tooltip's id, with the hover label appended alongside it.
            lumina::core::VNode wrap(lumina::core::VNode content) const;

        private:
            std::string id;
            std::string text;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TOOLTIP_H
