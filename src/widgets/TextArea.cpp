//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/TextArea.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    TextArea::TextArea(std::string id, std::string value, int rows)
        : id(std::move(id)), value(std::move(value)), rows(rows) {}

    TextArea::~TextArea() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode TextArea::build() const {
        std::string html =
            std::format("<textarea id=\"{}\" class=\"lumina-input\" data-lumina-event=\"change\" rows=\"{}\"", id, rows);
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        // Unlike <input>, a textarea's content is its text node, not a
        // `value` attribute -- escaped for the same reason every other
        // widget escapes user-supplied text going into a text node.
        html += customAttributes.toHtml() + ">" + lumina::core::escapeHtml(value) + "</textarea>";
        lumina::core::VNode node(id, std::move(html));
        // `.value =` works identically for a <textarea> as for an <input>
        // client-side (see www/index.html's "setValue" case) even though
        // the initial HTML represents it differently (text content vs. a
        // value attribute) -- no special-casing needed here.
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(value);
        return node;
    }
} // widgets
// lumina
