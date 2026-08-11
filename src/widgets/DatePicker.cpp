//
// Created by syed tanveer hussain on 08/08/2026.
//

#include "lumina/widgets/DatePicker.h"

#include "lumina/core/Builder.h"
#include "lumina/style/ColorScheme.h"

#include <utility>

namespace lumina::widgets {
    DatePicker::DatePicker(std::string id, std::string value, std::string min, std::string max)
        : id(std::move(id)), value(std::move(value)), min(std::move(min)), max(std::move(max)) {}

    DatePicker::~DatePicker() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode DatePicker::build() const {
        std::string html = "<input type=\"date\" id=\"" + id + "\" class=\"lumina-input\" data-lumina-event=\"change\" value=\"" +
                            lumina::core::escapeHtml(value) + "\"";
        if (!min.empty()) {
            html += " min=\"" + lumina::core::escapeHtml(min) + "\"";
        }
        if (!max.empty()) {
            html += " max=\"" + lumina::core::escapeHtml(max) + "\"";
        }
        std::string css = lumina::style::toCss(visualStyle);
        // The date input's calendar icon is browser-native chrome, painted
        // per the inherited CSS `color-scheme` (from www/index.html's
        // :root, following the OS). An app with its own light/dark switch
        // can set this field's background independent of the OS theme --
        // the inline background wins the cascade, but color-scheme doesn't
        // follow it, so the icon can end up wrong-contrast. Computed here
        // from this instance's actual background (see colorSchemeFor())
        // so the icon always matches. No-op when no background is set.
        css += lumina::style::colorSchemeFor(visualStyle.background);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";
        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        node.setOwnValue(value);
        return node;
    }
} // widgets
// lumina
