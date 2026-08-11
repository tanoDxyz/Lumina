//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/layouts/Card.h"

#include <utility>

namespace lumina::layouts {
    Card::Card(std::string id) : id(std::move(id)) {
        // Starting-point defaults, overridable via style(). Elevation 2 is
        // a modest lift, distinguishing a card from the page without a
        // heavy shadow.
        visualStyle.cornerRadius = 8;
        visualStyle.padding = lumina::style::EdgeInsets::all(16);
        visualStyle.gap = 8;
        visualStyle.elevation = 2;
    }

    Card::Card(CardProps props, std::function<void()> body) : id(std::move(props.id)) {
        // Same defaults as the plain constructor -- just a different way
        // to populate children.
        visualStyle.cornerRadius = 8;
        visualStyle.padding = lumina::style::EdgeInsets::all(16);
        visualStyle.gap = props.gap.value_or(8.0f);
        visualStyle.elevation = 2;
        lumina::core::BuilderScope scope(*this);
        body();
    }

    Card::~Card() {
        lumina::core::registerWithCurrentParent(build());
    }

    Card& Card::addChild(lumina::core::VNode child) {
        children.push_back(std::move(child));
        return *this;
    }

    lumina::core::VNode Card::build() const {
        const std::string css =
            "display:flex;flex-direction:column;" + lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-card\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
                            customAttributes.toHtml() + ">";
        for (const auto& child : children) {
            html += child.getOutput();
        }
        html += "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        for (const auto& child : children) {
            node.addChild(child);
        }
        return node;
    }
} // layouts
// lumina
