//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Rating.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    Rating::Rating(std::string id, int value, int maxStars)
        : id(std::move(id)), value(value), maxStars(maxStars) {}

    Rating::~Rating() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Rating::build() const {
        // DOM order maxStars..1 (reverse), not 1..maxStars -- see this
        // class's own doc comment and www/index.html's
        // `.lumina-rating-star` rules for why: combined with
        // flex-direction:row-reverse there, this reversed DOM order is
        // exactly what makes the pure-CSS hover-preview trick work.
        std::string inner;
        for (int star = maxStars; star >= 1; --star) {
            const bool filled = star <= value;
            inner += std::format(
                "<button type=\"button\" class=\"lumina-rating-star{}\" value=\"{}\" "
                "data-lumina-event=\"click\" data-lumina-target=\"{}\">&#9733;</button>",
                filled ? " lumina-rating-star-filled" : "", star, id);
        }

        std::string html = "<div id=\"" + id + "\" class=\"lumina-rating\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + inner + "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
