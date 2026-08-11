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
        // --lumina-fill is a CSS custom property read by .lumina-slider's
        // stylesheet rule (var(--lumina-fill, 0%)) so the track visibly
        // fills to the current value. Folded into the same `css` string
        // as the Style-derived CSS below (not a second style attribute --
        // HTML would drop the duplicate) and set via setOwnStyle, so a
        // value-only change still moves the fill along with it.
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
