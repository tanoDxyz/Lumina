//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/ProgressBar.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <format>
#include <utility>

namespace lumina::widgets {
    ProgressBar::ProgressBar(std::string id, double value, float heightPx)
        : id(std::move(id)), value(value), heightPx(heightPx) {}

    ProgressBar::~ProgressBar() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode ProgressBar::build() const {
        // "var(--lumina-primary)" as a literal fallback string, not
        // "currentColor" -- resolves through the CSS custom property
        // www/index.html defines for exactly this (see its own header
        // comment), so an unstyled ProgressBar's fill reads as the real
        // themed accent color and adapts to light/dark, rather than
        // whatever this element's inherited text color happens to be.
        const std::string fillColor = visualStyle.textColor ? visualStyle.textColor->toCss() : "var(--lumina-primary)";

        // Structural declarations (position/overflow/height) are appended
        // *after* toCss()'s general output, same ordering rationale as
        // Spinner::build() -- last declaration wins the cascade, so these
        // always take effect regardless of what toCss() already emitted.
        // The track's own background/corner-radius only get a default
        // here if the caller didn't already set one via style() -- unlike
        // Spinner's ring, which always overrides border/radius outright.
        // Same var()-not-hardcoded-rgba reasoning as fillColor above for
        // the track's own background.
        std::string css = lumina::style::toCss(visualStyle);
        css += std::format("position:relative;overflow:hidden;height:{}px;", heightPx);
        if (!visualStyle.background) {
            css += "background-color:var(--lumina-border);";
        }
        if (visualStyle.cornerRadius <= 0) {
            css += "border-radius:999px;";
        }

        const double clampedValue = std::clamp(value, 0.0, 1.0);
        const std::string fillHtml = std::format(
            "<div style=\"height:100%;width:{}%;background-color:{};transition:width 0.2s;\"></div>",
            clampedValue * 100.0, fillColor);

        std::string html = "<div id=\"" + id + "\" class=\"lumina-progressbar\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
                            customAttributes.toHtml() + ">" + fillHtml + "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
