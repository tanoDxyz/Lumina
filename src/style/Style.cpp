//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/style/Style.h"

#include <sstream>

namespace lumina::style {
    namespace {
        std::string toCss(Align align) {
            switch (align) {
                case Align::Start: return "flex-start";
                case Align::Center: return "center";
                case Align::End: return "flex-end";
                case Align::Stretch: return "stretch";
                case Align::SpaceBetween: return "space-between";
                case Align::SpaceAround: return "space-around";
                case Align::SpaceEvenly: return "space-evenly";
            }
            return "flex-start"; // unreachable for a valid enum value
        }

        std::string toCss(FlexWrap wrap) {
            switch (wrap) {
                case FlexWrap::NoWrap: return "nowrap";
                case FlexWrap::Wrap: return "wrap";
                case FlexWrap::WrapReverse: return "wrap-reverse";
            }
            return "nowrap"; // unreachable for a valid enum value
        }

        std::string toCss(BorderStyle style) {
            switch (style) {
                case BorderStyle::Solid: return "solid";
                case BorderStyle::Dashed: return "dashed";
                case BorderStyle::Dotted: return "dotted";
                case BorderStyle::None: return "none";
            }
            return "solid"; // unreachable for a valid enum value
        }

        // "top right bottom left" -- the CSS shorthand order, which is why
        // this is *not* the same as EdgeInsets's own top/right/bottom/left
        // field order coincidence: it's deliberate, matching the CSS spec's
        // own clockwise-from-top convention.
        std::string toCss(const EdgeInsets& insets) {
            std::ostringstream out;
            out << insets.top << "px " << insets.right << "px "
                << insets.bottom << "px " << insets.left << "px";
            return out.str();
        }
    } // namespace

    std::string toCss(const Style& style) {
        std::ostringstream css;

        if (style.background) {
            css << "background-color:" << style.background->toCss() << ";";
        }
        if (style.border) {
            css << "border:" << style.border->width << "px " << toCss(style.border->style) << " "
                << style.border->color.toCss() << ";";
        }
        if (style.cornerRadius > 0) {
            css << "border-radius:" << style.cornerRadius << "px;";
        }
        if (style.opacity) {
            css << "opacity:" << *style.opacity << ";";
        }
        if (style.width) {
            css << "width:" << style.width->toCss() << ";";
        }
        if (style.height) {
            css << "height:" << style.height->toCss() << ";";
        }
        if (style.fontFamily) {
            css << "font-family:" << *style.fontFamily << ";";
        }
        if (style.fontSize) {
            css << "font-size:" << *style.fontSize << "px;";
        }
        if (style.fontWeight) {
            css << "font-weight:" << (*style.fontWeight == FontWeight::Bold ? "700" : "400") << ";";
        }
        if (style.textColor) {
            css << "color:" << style.textColor->toCss() << ";";
        }
        if (!style.padding.isZero()) {
            css << "padding:" << toCss(style.padding) << ";";
        }
        if (!style.margin.isZero()) {
            css << "margin:" << toCss(style.margin) << ";";
        }
        if (style.gap) {
            css << "gap:" << *style.gap << "px;";
        }
        if (style.alignItems) {
            css << "align-items:" << toCss(*style.alignItems) << ";";
        }
        if (style.justifyContent) {
            css << "justify-content:" << toCss(*style.justifyContent) << ";";
        }
        if (style.flexWrap) {
            css << "flex-wrap:" << toCss(*style.flexWrap) << ";";
        }
        if (style.alignContent) {
            css << "align-content:" << toCss(*style.alignContent) << ";";
        }
        if (style.flexGrow) {
            css << "flex-grow:" << *style.flexGrow << ";";
        }
        if (style.flexShrink) {
            css << "flex-shrink:" << *style.flexShrink << ";";
        }
        if (style.flexBasis) {
            css << "flex-basis:" << style.flexBasis->toCss() << ";";
        }
        if (style.alignSelf) {
            css << "align-self:" << toCss(*style.alignSelf) << ";";
        }
        if (style.order) {
            css << "order:" << *style.order << ";";
        }
        if (style.rawCss) {
            css << *style.rawCss;
        }

        return css.str();
    }
} // style
// lumina
