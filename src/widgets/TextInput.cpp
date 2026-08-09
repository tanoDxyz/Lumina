//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/TextInput.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    TextInput::TextInput(std::string id, std::string value, std::string placeholder)
        : id(std::move(id)), value(std::move(value)), placeholder(std::move(placeholder)) {}

    TextInput::~TextInput() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode TextInput::build() const {
        std::string html = "<input type=\"text\" id=\"" + id + "\" class=\"lumina-input\" data-lumina-event=\"change\" value=\"" +
                            lumina::core::escapeHtml(value) + "\"";
        if (!placeholder.empty()) {
            html += " placeholder=\"" + lumina::core::escapeHtml(placeholder) + "\"";
        }
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";
        lumina::core::VNode node(id, std::move(html));
        // Opts this node into the diff engine's value-patching path (see
        // VNode::getOwnValue) -- a re-render triggered by something
        // unrelated to this field (another widget's state changing, a
        // Theme switch) now patches style/value in place via
        // setAttribute/`.value =` instead of destroying and recreating
        // this <input>, which would otherwise silently steal focus and
        // any uncommitted keystrokes.
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(value);
        return node;
    }
} // widgets
// lumina
