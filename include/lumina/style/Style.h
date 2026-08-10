//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_STYLE_H
#define PROJECT_STYLE_H
#include "lumina/style/Color.h"
#include "lumina/style/EdgeInsets.h"
#include "lumina/style/Length.h"

#include <optional>
#include <string>

namespace lumina::style {
    enum class FontWeight { Normal, Bold };

    // The common flexbox alignment keywords Row/Column/Card expose. Not
    // every CSS align-items/justify-content keyword is represented (no
    // baseline, no safe/unsafe variants) -- add one when a widget actually
    // needs it, same rule as everything else in this struct.
    //
    // @warning Shared across alignItems, justifyContent, alignContent, AND
    // alignSelf below -- real CSS doesn't actually accept the same value
    // set for all four (align-items/align-self have no space-between/
    // space-around/space-evenly; justify-content/align-content have no
    // baseline). One enum here trades a small amount of "you could
    // technically ask for an invalid combination" for not needing four
    // near-identical enums -- the same judgment call FontWeight/Align
    // already make elsewhere in this file. Misuse produces invalid CSS
    // the browser ignores, not a crash.
    enum class Align { Start, Center, End, Stretch, SpaceBetween, SpaceAround, SpaceEvenly };

    // flex-wrap: whether a flex container's children are forced onto one
    // line (NoWrap, the flexbox default) or allowed to wrap onto
    // additional lines.
    enum class FlexWrap { NoWrap, Wrap, WrapReverse };

    enum class BorderStyle { Solid, Dashed, Dotted, None };

    struct Border {
        float width = 1.0f;
        Color color = Color::rgb(0, 0, 0);
        // Defaulted so every existing `Border{width, color}` call site
        // (aggregate init, positional) keeps compiling unchanged -- this
        // field just picks up Solid, the CSS default this struct always
        // rendered before BorderStyle existed.
        BorderStyle style = BorderStyle::Solid;
    };

    // One widget's visual properties, in the vocabulary the C++ API
    // exposes -- but unlike the retired display-list model, this compiles
    // straight to an inline `style="..."` attribute (see toCss() in
    // Style.cpp) rather than driving a server-side layout pass. Two
    // consequences worth being explicit about:
    //
    //  - There is no measure/layout/paint contract here, and no
    //    Constraints -- the browser lays out the generated HTML/CSS
    //    itself, same as it always has for Button/Picker/Row/Column.
    //  - There is no Style::mergedWithChild()/inheritance-resolution step
    //    either. Real CSS already inherits font-family/font-size/color
    //    down the DOM tree for free -- Lumina doesn't need to reimplement
    //    that as long as widgets avoid re-asserting typography that's
    //    already set higher up the tree. Only set fontFamily/fontSize/
    //    fontWeight/textColor where a widget actually wants to override
    //    what it would otherwise inherit.
    struct Style {
        std::optional<Color> background;
        std::optional<Border> border;
        float cornerRadius = 0;
        std::optional<float> opacity;

        // Material-Design-style elevation, 0-5 -- a small preset shadow
        // scale rather than a fully custom box-shadow API, matching this
        // struct's own "typed API for the common case, rawCss for
        // anything custom" philosophy (see rawCss's own doc comment
        // below). Unset (the default) renders no shadow; higher values
        // render a progressively larger, softer, more diffuse shadow --
        // the same "further off the page = bigger, softer shadow"
        // physical metaphor Material Design's own elevation system uses.
        // Clamped to [0, 5] in toCss() -- a caller-supplied value outside
        // that range is a mistake, not something worth crashing over
        // (same trust level as ProgressBar's own unclamped `value`). A
        // caller that wants a specific, non-preset shadow (a colored
        // glow, an inset shadow, ...) reaches for `rawCss` instead, the
        // same as for any other property this typed API doesn't model.
        std::optional<int> elevation;

        // Unset means "don't constrain it" -- the browser sizes the
        // element from its content/flex context, same as leaving a plain
        // <div> unsized in ordinary CSS. See lumina::style::Length for
        // what forms these accept (px, percent, or an explicit `auto`).
        std::optional<Length> width;
        std::optional<Length> height;

        std::optional<std::string> fontFamily;
        std::optional<float> fontSize;
        std::optional<FontWeight> fontWeight;
        std::optional<Color> textColor;

        EdgeInsets padding;
        EdgeInsets margin;

        // Flex-container-only properties -- apply to a widget that arranges
        // *children* (Row/Column/Card). Harmless (simply unused) on a
        // non-container widget like Button, so kept on the one shared
        // Style rather than a separate ContainerStyle, the same reasoning
        // extended below to the flex-item-only properties.
        std::optional<float> gap;
        std::optional<Align> alignItems;
        std::optional<Align> justifyContent;
        std::optional<FlexWrap> flexWrap;
        // Only visible when flexWrap allows more than one line -- CSS
        // itself ignores align-content on a single-line container, so
        // this is a no-op (not an error) unless flexWrap is also set.
        std::optional<Align> alignContent;

        // Flex-item-only properties -- apply to a widget as a *child* of
        // some flex container (i.e. almost everything, since Row/Column/
        // Card are the containers). Unset behaves exactly like ordinary
        // CSS: flexGrow/flexShrink default to their normal flex initial
        // values (0 and 1), flexBasis to auto, alignSelf to the parent's
        // own alignItems, order to source order -- setting nothing here
        // changes nothing about how these already behave.
        std::optional<float> flexGrow;
        std::optional<float> flexShrink;
        std::optional<Length> flexBasis;
        // Overrides the parent container's alignItems for this one child
        // -- e.g. one item in a Row whose alignItems is Center can still
        // stretch to the row's full height via alignSelf = Stretch. This
        // is the actual mechanism behind "match parent" on the cross
        // axis; a bare width/height percentage does not reliably do this
        // inside a flex container (see this struct's width/height notes).
        std::optional<Align> alignSelf;
        // Visual reordering within the parent, independent of this
        // node's actual position in the tree/DOM -- lower values render
        // first. Does not affect the diff engine's keyed matching (still
        // by id, never by order) or tab/focus order (still DOM order),
        // only paint position -- the same trade-off real CSS `order` has.
        std::optional<int> order;

        // Escape hatch: raw CSS declarations appended verbatim after
        // everything else above, so it can override a generated
        // declaration if the two conflict. No validation -- this is
        // trusted developer input, the same trust level as any other
        // string literal in application code, not user input.
        std::optional<std::string> rawCss;
    };

    // Compiles `style` into a CSS declaration string suitable for an
    // inline `style="..."` attribute, e.g. "background-color:rgba(30,30,
    // 30,1);padding:8px 8px 8px 8px;". Empty fields contribute nothing --
    // an all-default Style produces an empty string, and callers should
    // skip emitting the `style` attribute at all in that case (see
    // Button::build() for the pattern).
    std::string toCss(const Style& style);
} // style
// lumina

#endif //PROJECT_STYLE_H
