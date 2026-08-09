//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/NumberInput.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    NumberInput::NumberInput(std::string id, double value, std::optional<double> min,
                              std::optional<double> max, double step)
        : id(std::move(id)), value(value), min(min), max(max), step(step) {}

    NumberInput::~NumberInput() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode NumberInput::build() const {
        std::string html = std::format(
            "<input type=\"number\" id=\"{}\" class=\"lumina-input\" data-lumina-event=\"change\" value=\"{}\" step=\"{}\"",
            id, value, step);
        if (min) {
            html += std::format(" min=\"{}\"", *min);
        }
        if (max) {
            html += std::format(" max=\"{}\"", *max);
        }
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";
        lumina::core::VNode node(id, std::move(html));
        // std::format("{}", value) here matches exactly how `value` was
        // embedded in the attribute above -- same clean, no-trailing-
        // zeros representation std::to_string wouldn't give (see
        // Color::toCss's doc comment for the same concern) -- so the
        // ownValue diff comparison is comparing like with like.
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(std::format("{}", value));
        return node;
    }
} // widgets
// lumina
