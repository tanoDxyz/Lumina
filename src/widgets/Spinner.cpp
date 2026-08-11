//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Spinner.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    Spinner::Spinner(std::string id, float sizePx) : id(std::move(id)), sizePx(sizePx) {}

    Spinner::~Spinner() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Spinner::build() const {
        // style().border sets the ring's track color/thickness;
        // style().textColor sets the spinning highlight; both fall back
        // to defaults. Appended after toCss()'s output so these win the
        // cascade (last declaration wins in inline CSS). Falls back to
        // var(--lumina-border)/var(--lumina-primary), not a hardcoded
        // color, so it adapts to light/dark themes.
        const float borderWidth = visualStyle.border ? visualStyle.border->width : 2.0f;
        const std::string trackColor =
            visualStyle.border ? visualStyle.border->color.toCss() : "var(--lumina-border)";
        const std::string accentColor = visualStyle.textColor ? visualStyle.textColor->toCss() : "var(--lumina-primary)";

        std::string css = lumina::style::toCss(visualStyle);
        css += std::format(
            "width:{}px;height:{}px;border-radius:50%;border:{}px solid {};"
            "border-top-color:{};animation:lumina-spin 0.8s linear infinite;",
            sizePx, sizePx, borderWidth, trackColor, accentColor);

        std::string html = "<div id=\"" + id + "\" class=\"lumina-spinner\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
                            customAttributes.toHtml() + "></div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
