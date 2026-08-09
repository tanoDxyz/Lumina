//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Slider.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <format>
#include <utility>

namespace lumina::widgets {
    Slider::Slider(std::string id, double min, double max, double value, double step)
        : id(std::move(id)), min(min), max(max), value(value), step(step) {}

    Slider::~Slider() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Slider::build() const {
        // --lumina-fill is a plain CSS custom property, not a real Style
        // field -- exists purely for .lumina-slider's own stylesheet rule
        // (see www/index.html) to read back via var(--lumina-fill, 0%), so
        // an unstyled Slider's track visibly fills up to the current value
        // instead of being a flat, uniformly-colored bar. Folded into the
        // same combined `css` string (and the same setOwnStyle call) as
        // the real Style-derived css below, rather than a second
        // style="..." attribute on this element -- HTML silently drops a
        // duplicate attribute, keeping only the first one it saw, so both
        // have to share one. It's also *why* this lives inside ownStyle at
        // all rather than being bolted onto the html string afterward: a
        // value-only change (setOwnValue, below) still needs the filled
        // portion to move along with it, and only a change the diff engine
        // actually sees as a style difference triggers that update.
        const double range = max - min;
        const double fillPercent = range > 0.0 ? std::clamp((value - min) / range, 0.0, 1.0) * 100.0 : 0.0;
        const std::string css = std::format("--lumina-fill:{}%;", fillPercent) + lumina::style::toCss(visualStyle);
        std::string html = std::format(
            "<input type=\"range\" id=\"{}\" class=\"lumina-slider\" data-lumina-event=\"change\" min=\"{}\" max=\"{}\" "
            "step=\"{}\" value=\"{}\" style=\"{}\"",
            id, min, max, step, value, lumina::core::escapeHtml(css));
        html += customAttributes.toHtml() + ">";
        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(std::format("{}", value));
        return node;
    }
} // widgets
// lumina
