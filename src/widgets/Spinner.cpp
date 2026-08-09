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
        // style().border, if set, becomes the ring's track color/thickness;
        // style().textColor, if set, becomes the spinning highlight. Both
        // fall back to sensible defaults. The ring/animation declarations
        // are appended *after* toCss()'s general output (padding, margin,
        // background, etc. all still apply if the caller set them) so they
        // win the CSS cascade regardless of whatever border/corner-radius
        // toCss() may have already emitted from the same Style object --
        // last declaration of a given property wins in inline CSS.
        // var(--lumina-border)/var(--lumina-primary), not a hardcoded
        // rgba()/currentColor -- same reasoning as ProgressBar::build()'s
        // matching fallbacks: resolves through www/index.html's own CSS
        // custom properties, so an unstyled Spinner's ring/highlight are
        // real themed colors that adapt to light/dark instead of a fixed
        // guess (the old rgba(255,255,255,0.2) track was tuned for a dark
        // background specifically and read as barely-visible on a light
        // one).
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
