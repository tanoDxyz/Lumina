//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/layouts/Column.h"

#include <utility>

namespace lumina::layouts {
    Column::Column(std::string id, bool reverse) : id(std::move(id)), reverse(reverse) {}

    Column::Column(ColumnProps props, std::function<void()> body)
        : id(std::move(props.id)), reverse(props.reverse) {
        if (props.gap) {
            visualStyle.gap = *props.gap;
        }
        lumina::core::BuilderScope scope(*this);
        body();
    }

    Column::~Column() {
        lumina::core::registerWithCurrentParent(build());
    }

    Column& Column::addChild(lumina::core::VNode child) {
        children.push_back(std::move(child));
        return *this;
    }

    lumina::core::VNode Column::build() const {
        const std::string css = "display:flex;flex-direction:" +
                                 std::string(reverse ? "column-reverse;" : "column;") +
                                 lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-column\" style=\"" + lumina::core::escapeHtml(css) + "\"" +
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
