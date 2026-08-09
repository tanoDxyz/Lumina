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
    // Wraps another widget's already-built VNode with a hover-revealed
    // text label. Unlike every other widget in this set, Tooltip needs no
    // server round trip at all once rendered -- showing/hiding on hover is
    // real CSS (:hover), which (per Style's own doc comment) can never be
    // expressed through an inline `style="..."` attribute alone. The two
    // shared rules that make it work (`.lumina-tooltip-wrap`,
    // `.lumina-tooltip-label`, and the :hover rule connecting them) live
    // once in www/index.html's stylesheet -- the same reasoning as
    // Spinner's `@keyframes lumina-spin` rule, which has the identical
    // "inline style can use it, only a real stylesheet can define it"
    // constraint.
    class Tooltip {
        public:
            Tooltip(std::string id, std::string text);

            // The floating label's own visual properties (background,
            // text color, padding, corner radius, ...). Sensible defaults
            // apply for whatever's left unset.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the wrapper, not the
            // label.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Wraps `content` in a positioned container carrying this
            // tooltip's own id, with the hover label appended alongside
            // it -- same "wrap a child VNode in a keyed container" shape
            // Expansion/Dialog/Tabs already use for their own children.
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
