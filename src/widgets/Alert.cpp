//
// Created by syed tanveer hussain on 11/08/2026.
//

#include "lumina/widgets/Alert.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/detail/LeafElement.h"

#include <utility>

namespace lumina::widgets {
    namespace {
        // Same four-color palette as NotificationCenter.cpp, for visual
        // consistency across the catalog.
        const lumina::style::Color kInfoColor = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
        const lumina::style::Color kSuccessColor = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c);
        const lumina::style::Color kWarnColor = lumina::style::Color::rgb(0xee, 0xae, 0x5c);
        const lumina::style::Color kErrorColor = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);

        // Accent color plus the "[WARN]"/"[ERROR]" bracket convention,
        // matching NotificationCenter.cpp's accentFor().
        std::pair<lumina::style::Color, std::string> accentFor(Alert::Level level) {
            switch (level) {
                case Alert::Level::Success:
                    return {kSuccessColor, ""};
                case Alert::Level::Warn:
                    return {kWarnColor, "[WARN] "};
                case Alert::Level::Error:
                    return {kErrorColor, "[ERROR] "};
                case Alert::Level::Info:
                default:
                    return {kInfoColor, ""};
            }
        }
    } // namespace

    Alert::Alert(std::string id, std::string text, Level level, bool dismissible)
        : id(std::move(id)), text(std::move(text)), level(level), dismissible(dismissible) {}

    Alert::~Alert() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Alert::build() const {
        const auto [accent, prefix] = accentFor(level);
        std::string innerHtml = "<div style=\"flex:1;\">";
        if (!prefix.empty()) {
            innerHtml += "<strong style=\"color:" + accent.toCss() + ";\">" + lumina::core::escapeHtml(prefix) +
                         "</strong>";
        }
        innerHtml += lumina::core::escapeHtml(text) + "</div>";

        if (dismissible) {
            innerHtml += "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                         "-dismiss\" style=\"cursor:pointer;border:none;background:none;font:inherit;"
                         "color:inherit;line-height:1;padding:0;font-size:1.1rem;opacity:0.7;\">&times;</button>";
        }

        return detail::buildLeafElement(
            id, "div", "lumina-alert",
            "display:flex;align-items:flex-start;gap:12px;border-left:4px solid " + accent.toCss() +
                ";background:rgba(255,255,255,0.04);border-radius:6px;padding:10px 14px;",
            visualStyle, customAttributes, innerHtml);
    }
} // widgets
// lumina
