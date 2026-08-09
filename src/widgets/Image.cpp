//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Image.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Image::Image(std::string id, std::string src, std::string alt)
        : id(std::move(id)), src(std::move(src)), alt(std::move(alt)) {}

    Image::~Image() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Image::build() const {
        std::string html = "<img id=\"" + id + "\" class=\"lumina-image\" src=\"" + lumina::core::escapeHtml(src) +
                            "\" alt=\"" + lumina::core::escapeHtml(alt) + "\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
