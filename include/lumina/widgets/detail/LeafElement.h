//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_LEAFELEMENT_H
#define PROJECT_LEAFELEMENT_H
#include <string>
#include <string_view>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets::detail {
    // The "<tag id=".." class=".." ...>innerHtml</tag>" shape a handful of
    // simple leaf widgets (Button, GlowButton, Badge, Link, Divider,
    // Chip's outer shell) all hand-wrote identically. Header-only: pure
    // string assembly, no extra dependency, no CMakeLists.txt entry
    // needed to adopt it.
    //
    // Deliberately narrow -- only knows the leaf shape (a leaf never
    // calls setOwnStyle()/setOwnAttributes(), unlike a container). A
    // widget with children, a form value (ownValue), or CSS-cascade
    // ordering that matters (Spinner/ProgressBar's var(--lumina-...)
    // fallback) doesn't fit and shouldn't be forced onto this.
    //
    // @param id The element's id -- becomes both the HTML `id` attribute
    //        and the returned VNode's id.
    // @param tag The element tag, e.g. "button", "span", "a", "div".
    // @param cssClass The `class` attribute value (single class or
    //        space-separated list).
    // @param baseCss Structural CSS this widget always emits (e.g.
    //        Badge/Divider's fixed layout) -- prepended before `style`'s
    //        CSS, so the caller's declarations still win the cascade.
    //        Pass "" if there's nothing forced.
    // @param style This widget's Style, merged with `baseCss`; the
    //        `style="..."` attribute is omitted entirely if the combined
    //        result is empty.
    // @param attributes This widget's custom Attributes, appended after
    //        `style`.
    // @param innerHtml Already-escaped content between the open and close
    //        tags -- never escaped by this function (a widget with
    //        conditional inner markup builds that string itself first;
    //        see Chip.cpp).
    // @param extraTagAttrs Already-escaped extra attributes inserted
    //        after `class`, before `style` -- e.g. Link's `href="..."` or
    //        `data-lumina-event="click"`. Attribute order doesn't affect
    //        parsed HTML.
    inline lumina::core::VNode buildLeafElement(
        const std::string& id, std::string_view tag, std::string_view cssClass, std::string_view baseCss,
        const lumina::style::Style& style, const lumina::style::Attributes& attributes,
        std::string_view innerHtml, std::string_view extraTagAttrs = "") {
        std::string css = std::string(baseCss) + lumina::style::toCss(style);

        std::string html = "<" + std::string(tag) + " id=\"" + id + "\" class=\"" + std::string(cssClass) + "\"" +
                            std::string(extraTagAttrs);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += attributes.toHtml() + ">" + std::string(innerHtml) + "</" + std::string(tag) + ">";

        return lumina::core::VNode(id, std::move(html));
    }
} // namespace lumina::widgets::detail

#endif //PROJECT_LEAFELEMENT_H
