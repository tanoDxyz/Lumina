//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Breadcrumb.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <utility>

namespace lumina::widgets {
    Breadcrumb::Breadcrumb(std::string id, int maxVisible)
        : id(std::move(id)), maxVisible(std::max(2, maxVisible)) {}

    Breadcrumb::~Breadcrumb() {
        lumina::core::registerWithCurrentParent(build());
    }

    Breadcrumb& Breadcrumb::addSegment(Segment segment) {
        segments.push_back(std::move(segment));
        return *this;
    }

    lumina::core::VNode Breadcrumb::build() const {
        // `nullptr` stands in for the collapsed-middle ellipsis marker,
        // so the render loop below only has one shape to walk regardless
        // of whether truncation kicked in -- see this class's own doc
        // comment for exactly which segments survive it.
        std::vector<const Segment*> items;
        const bool truncated = static_cast<int>(segments.size()) > maxVisible;
        if (truncated) {
            items.push_back(&segments.front());
            items.push_back(nullptr);
            for (std::size_t i = segments.size() - static_cast<std::size_t>(maxVisible - 1); i < segments.size();
                 ++i) {
                items.push_back(&segments[i]);
            }
        } else {
            for (const auto& segment : segments) {
                items.push_back(&segment);
            }
        }

        // Structural look lives inline here (not in www/index.html),
        // same "baseCss" approach Badge/Divider take -- only the one
        // thing inline style genuinely can't express (the link's hover
        // underline) lives in a real CSS rule instead, see
        // www/index.html's own `.lumina-breadcrumb-link:hover`.
        std::string inner;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (i > 0) {
                inner += "<span style=\"opacity:0.5;padding:0 4px;\">&#8250;</span>";
            }
            if (items[i] == nullptr) {
                inner += "<span style=\"opacity:0.5;padding:0 4px;\">&#8230;</span>";
                continue;
            }
            const Segment& segment = *items[i];
            const bool isCurrent = i + 1 == items.size();
            if (isCurrent) {
                // The page the reader is already on -- plain text, not a
                // link back to itself (see this class's own doc comment).
                inner += "<span style=\"font-weight:600;\">" + lumina::core::escapeHtml(segment.label) + "</span>";
            } else {
                inner += "<button type=\"button\" class=\"lumina-breadcrumb-link\" value=\"" +
                         lumina::core::escapeHtml(segment.id) +
                         "\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                         "\" style=\"border:none;background:none;cursor:pointer;color:inherit;"
                         "font:inherit;padding:0;opacity:0.75;\">" +
                         lumina::core::escapeHtml(segment.label) + "</button>";
            }
        }

        const std::string css = "display:flex;align-items:center;flex-wrap:wrap;" + lumina::style::toCss(visualStyle);
        std::string html = "<nav id=\"" + id + "\" class=\"lumina-breadcrumb\" style=\"" +
                            lumina::core::escapeHtml(css) + "\"" + customAttributes.toHtml() + ">" + inner + "</nav>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
