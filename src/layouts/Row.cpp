//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/layouts/Row.h"

#include <utility>

namespace lumina::layouts {
    Row::Row(std::string id, bool reverse) : id(std::move(id)), reverse(reverse) {}

    Row::Row(RowProps props, std::function<void()> body)
        : id(std::move(props.id)), reverse(props.reverse) {
        if (props.gap) {
            visualStyle.gap = *props.gap;
        }
        lumina::core::BuilderScope scope(*this);
        body();
    }

    Row::~Row() {
        lumina::core::registerWithCurrentParent(build());
    }

    Row& Row::addChild(lumina::core::VNode child) {
        children.push_back(std::move(child));
        return *this;
    }

    lumina::core::VNode Row::build() const {
        // display/flex-direction are structural -- what makes this a Row
        // at all -- so they're always present, ahead of whatever the
        // caller configured via style() (gap, alignment, background,
        // padding, ...).
        const std::string css = "display:flex;flex-direction:" +
                                 std::string(reverse ? "row-reverse;" : "row;") +
                                 lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-row\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
                            customAttributes.toHtml() + ">";
        for (const auto& child : children) {
            html += child.getOutput();
        }
        html += "</div>";

        lumina::core::VNode node(id, std::move(html));
        // Raw (un-HTML-escaped) CSS -- unlike `html` above, this is meant
        // for a JSON string field applied via setAttribute(), not embedded
        // in an HTML attribute, so it doesn't go through escapeHtml. See
        // VNode::getOwnStyle()'s doc comment for why this exists.
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        for (const auto& child : children) {
            node.addChild(child);
        }
        return node;
    }
} // layouts
// lumina
