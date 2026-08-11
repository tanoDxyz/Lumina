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

    // Common flexbox alignment keywords Row/Column/Card expose. Not every
    // CSS align-items/justify-content keyword is represented (no baseline,
    // no safe/unsafe) -- add one when a widget needs it.
    //
    // @warning Shared across alignItems, justifyContent, alignContent, and
    // alignSelf, but real CSS doesn't accept the same values for all four
    // (align-items/align-self lack space-between/around/evenly;
    // justify-content/align-content lack baseline). Trades a small risk of
    // an invalid combination for avoiding four near-identical enums.
    // Misuse produces invalid CSS the browser ignores, not a crash.
    enum class Align { Start, Center, End, Stretch, SpaceBetween, SpaceAround, SpaceEvenly };

    // flex-wrap: whether children are forced onto one line (NoWrap, the
    // default) or allowed to wrap.
    enum class FlexWrap { NoWrap, Wrap, WrapReverse };

    enum class BorderStyle { Solid, Dashed, Dotted, None };

    struct Border {
        float width = 1.0f;
        Color color = Color::rgb(0, 0, 0);
        // Defaulted so existing `Border{width, color}` call sites keep
        // compiling -- picks up Solid, the prior implicit default.
        BorderStyle style = BorderStyle::Solid;
    };

    // One widget's visual properties. Compiles straight to an inline
    // `style="..."` attribute (see toCss() in Style.cpp), not a
    // server-side layout pass. Two consequences:
    //
    //  - No measure/layout/paint contract, no Constraints -- the browser
    //    lays out the generated HTML/CSS itself.
    //  - No inheritance-resolution step -- real CSS already inherits
    //    font-family/font-size/color down the DOM tree. Only set
    //    fontFamily/fontSize/fontWeight/textColor to override what a
    //    widget would otherwise inherit.
    struct Style {
        std::optional<Color> background;
        std::optional<Border> border;
        float cornerRadius = 0;
        std::optional<float> opacity;

        // Material-Design-style elevation, 0-5 -- a preset shadow scale
        // instead of a full box-shadow API (see rawCss below for custom
        // shadows). Unset renders no shadow; higher values render a
        // larger, softer shadow. Clamped to [0, 5] in toCss() -- an
        // out-of-range value is a caller mistake, not worth crashing over.
        std::optional<int> elevation;

        // Unset means "don't constrain it" -- the browser sizes the
        // element from content/flex context. See lumina::style::Length
        // for accepted forms (px, percent, or explicit `auto`).
        std::optional<Length> width;
        std::optional<Length> height;

        std::optional<std::string> fontFamily;
        std::optional<float> fontSize;
        std::optional<FontWeight> fontWeight;
        std::optional<Color> textColor;

        EdgeInsets padding;
        EdgeInsets margin;

        // Flex-container-only properties -- apply to a widget arranging
        // children (Row/Column/Card). Unused, harmless on other widgets,
        // so kept on the shared Style rather than a separate type.
        std::optional<float> gap;
        std::optional<Align> alignItems;
        std::optional<Align> justifyContent;
        std::optional<FlexWrap> flexWrap;
        // Only visible when flexWrap allows more than one line -- a no-op
        // unless flexWrap is also set.
        std::optional<Align> alignContent;

        // Flex-item-only properties -- apply to a widget as a child of a
        // flex container. Unset behaves like ordinary CSS: flexGrow/
        // flexShrink default to 0/1, flexBasis to auto, alignSelf to the
        // parent's alignItems, order to source order.
        std::optional<float> flexGrow;
        std::optional<float> flexShrink;
        std::optional<Length> flexBasis;
        // Overrides the parent's alignItems for this one child -- e.g. an
        // item in a Center-aligned Row can still stretch to full height
        // via alignSelf = Stretch. The real mechanism for "match parent"
        // on the cross axis; a bare width/height percentage doesn't
        // reliably do this inside a flex container.
        std::optional<Align> alignSelf;
        // Visual reordering within the parent -- lower values render
        // first. Doesn't affect diff-engine matching (still by id) or
        // tab/focus order (still DOM order), only paint position.
        std::optional<int> order;

        // Escape hatch: raw CSS appended verbatim after everything above,
        // so it can override a generated declaration. No validation --
        // trusted developer input, not user input.
        std::optional<std::string> rawCss;
    };

    // Compiles `style` into a CSS declaration string for an inline
    // `style="..."` attribute, e.g. "background-color:rgba(30,30,30,1);
    // padding:8px 8px 8px 8px;". Empty fields contribute nothing -- an
    // all-default Style produces an empty string; callers should skip the
    // `style` attribute entirely in that case (see Button::build()).
    std::string toCss(const Style& style);
} // style
// lumina

#endif //PROJECT_STYLE_H
