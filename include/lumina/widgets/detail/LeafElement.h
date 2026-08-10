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
    // simple leaf widgets (Button, GlowButton, Badge, Link, Divider, Chip's
    // own outer shell) all hand-wrote identically -- see each one's own
    // build() before this existed, in git history, for the byte-identical
    // repetition this replaces. Header-only (no LeafElement.cpp): it's pure
    // string assembly with no dependency heavier than what every widget
    // already includes, so a widget adopting it needs no new CMakeLists.txt
    // entry anywhere -- one less thing to wire up per widget.
    //
    // Deliberately narrow, not a general "build any widget" abstraction:
    // it only knows the leaf shape (see Diff.cpp's own leaf/container
    // branch -- a leaf never calls setOwnStyle()/setOwnAttributes(), since
    // those are only ever consulted for a *container* node). A widget with
    // children, a form value (ownValue), or per-declaration CSS-cascade
    // ordering that matters (Spinner/ProgressBar's own var(--lumina-...)
    // fallback logic) doesn't fit this and shouldn't be forced onto it --
    // see the R&D note (if one landed) on why a handful of genuinely
    // boilerplate widgets calling a free function beats every widget
    // inheriting from a shared base.
    //
    // @param id The element's id -- becomes both the HTML `id` attribute
    //        and the returned VNode's own id.
    // @param tag The element tag, e.g. "button", "span", "a", "div".
    // @param cssClass The element's `class` attribute value (a single
    //        class or a space-separated list, e.g. GlowButton's
    //        conditional "lumina-glow-button lumina-glow-button-pulse").
    // @param baseCss Structural CSS this widget always emits regardless
    //        of what the caller styled (Badge/Divider's fixed layout
    //        declarations, say) -- prepended before `style`'s own CSS, so
    //        a caller's own declarations still win the cascade (last
    //        declaration of a given property wins in inline CSS). Pass
    //        "" for a widget with no forced declarations of its own
    //        (Button, GlowButton, Link).
    // @param style This widget's Style -- merged with `baseCss` and
    //        omitted entirely (no `style="..."` attribute at all) if the
    //        combined result is empty, same as every widget already did
    //        by hand.
    // @param attributes This widget's custom Attributes (see
    //        Attributes::toHtml()/getEntries()) -- appended after `style`,
    //        same position every widget already used.
    // @param innerHtml Already-escaped content between the open and close
    //        tags -- this function never escapes it (a widget with
    //        conditional inner markup, like Chip's remove-button, builds
    //        that full string itself first; see Chip.cpp).
    // @param extraTagAttrs Already-escaped extra attributes inserted right
    //        after `class`, before `style` -- e.g. Link's `href="..."` or
    //        Button/GlowButton's `data-lumina-event="click"`. Attribute
    //        order has no effect on parsed HTML, so this doesn't preserve
    //        each widget's original byte-for-byte attribute ordering, only
    //        its semantics -- verified by the existing test suite's own
    //        substring checks, none of which depend on attribute order.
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
