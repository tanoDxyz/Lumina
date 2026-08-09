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
        // <input type="date">'s calendar icon (and the popup calendar
        // itself, in Chromium) is partly browser-native chrome, painted
        // according to the *inherited* CSS `color-scheme` -- which
        // defaults to whatever www/index.html's :root sets from the OS/
        // browser's own prefers-color-scheme (see that file's own
        // comment). That's correct when nothing else is going on, but an
        // app with its OWN separate light/dark switch (a Theme picker
        // driving inline styles, e.g. gallery_example.cpp) can set this
        // field's *background* to light while the OS is still dark (or
        // vice versa) -- the inline background-color wins the cascade
        // same as always, but color-scheme doesn't derive from background-
        // color, so the browser keeps painting the icon for the OS's
        // scheme, which reads as "invisible" or wrong-contrast against
        // whatever background this field actually ended up with. Appended
        // here, inline, computed from the *real* background this instance
        // was given -- see lumina::style::colorSchemeFor()'s own doc
        // comment for the luminance heuristic -- so the icon always
        // matches whatever's actually on screen instead of a guess from
        // an unrelated OS setting. A no-op (empty string) when no
        // background was set at all, correctly leaving the OS-driven
        // default in effect for an otherwise-unstyled field.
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
