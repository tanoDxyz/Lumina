//
// Created by syed tanveer hussain on 07/08/2026.
//

#include "lumina/widgets/Chip.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    Chip::Chip(std::string id, std::string text, bool removable)
        : id(std::move(id)), text(std::move(text)), removable(removable) {}

    Chip::~Chip() {
        lumina::core::registerWithCurrentParent(build());
    }

    Chip& Chip::setRemoveTarget(std::string targetId, std::string reportedValue) {
        removeTargetId = std::move(targetId);
        removeValue = std::move(reportedValue);
        return *this;
    }

    lumina::core::VNode Chip::build() const {
        // Only the outer shell fits buildLeafElement()'s shape -- the
        // conditional remove-button is assembled into `innerHtml` first,
        // same as any other already-escaped inner content the helper
        // never looks inside of (see its own doc comment).
        std::string innerHtml = lumina::core::escapeHtml(text);
        if (removable) {
            const std::string targetId = removeTargetId.empty() ? id : removeTargetId;
            innerHtml += "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" +
                         lumina::core::escapeHtml(targetId) + "\"";
            if (!removeValue.empty()) {
                innerHtml += " value=\"" + lumina::core::escapeHtml(removeValue) + "\"";
            }
            innerHtml += " style=\"cursor:pointer;border:none;background:none;font:inherit;color:inherit;"
                         "line-height:1;padding:0;font-size:1rem;\">&times;</button>";
        }

        return detail::buildLeafElement(
            id, "span", "lumina-chip",
            "display:inline-flex;align-items:center;gap:6px;border-radius:999px;padding:4px 12px;"
            "font-size:0.85rem;line-height:1.4;",
            visualStyle, customAttributes, innerHtml);
    }
} // widgets
// lumina
