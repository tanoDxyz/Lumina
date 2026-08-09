//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/Avatar.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    Avatar::Avatar(std::string id, std::string text, float sizePx)
        : id(std::move(id)), text(std::move(text)), sizePx(sizePx) {}

    Avatar::~Avatar() {
        lumina::core::registerWithCurrentParent(build());
    }

    Avatar& Avatar::setImage(std::string src) {
        imageSrc = std::move(src);
        return *this;
    }

    lumina::core::VNode Avatar::build() const {
        // Shape (size, roundness, centering) is per-instance -- computed
        // here from sizePx, same as always. Color is not: an unstyled
        // Avatar's background used to be a hardcoded gray blob regardless
        // of theme; that fallback now lives in the .lumina-avatar
        // stylesheet rule (www/index.html) instead, as a real gradient
        // that adapts to light/dark -- so nothing here needs to check
        // `visualStyle.background` anymore. A caller who *does* set one
        // still wins outright, same as before: it lands in `css` below via
        // toCss(), and inline style always beats the class rule.
        std::string css = lumina::style::toCss(visualStyle);
        css += std::format(
            "width:{}px;height:{}px;border-radius:50%;display:flex;align-items:center;"
            "justify-content:center;overflow:hidden;font-size:{}px;",
            sizePx, sizePx, sizePx * 0.4f);

        const std::string inner = !imageSrc.empty()
            ? "<img src=\"" + lumina::core::escapeHtml(imageSrc) +
                  "\" alt=\"\" style=\"width:100%;height:100%;object-fit:cover;\">"
            : lumina::core::escapeHtml(text);

        std::string html = "<div id=\"" + id + "\" class=\"lumina-avatar\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
                            customAttributes.toHtml() + ">" + inner + "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
