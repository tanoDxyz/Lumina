//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/NotificationCenter.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Same fixed-literal palette Chart.cpp/LogPanel.cpp use, kept
        // consistent with the rest of the catalog's status-color
        // language. Success is new here (reuses the same green
        // LiveChart's up-trend arrow uses).
        const lumina::style::Color kInfoColor = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
        const lumina::style::Color kSuccessColor = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c);
        const lumina::style::Color kWarnColor = lumina::style::Color::rgb(0xee, 0xae, 0x5c);
        const lumina::style::Color kErrorColor = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);

        // Accent color plus an optional bracketed tag -- Info/Success stay
        // untagged (the colored left border already tells them apart),
        // Warn/Error get the same "[WARN]"/"[ERROR]" convention
        // LogPanel.cpp's rows use, so both widgets read as the same
        // severity language.
        std::pair<lumina::style::Color, std::string> accentFor(NotificationCenter::Level level) {
            switch (level) {
                case NotificationCenter::Level::Success:
                    return {kSuccessColor, ""};
                case NotificationCenter::Level::Warn:
                    return {kWarnColor, "[WARN] "};
                case NotificationCenter::Level::Error:
                    return {kErrorColor, "[ERROR] "};
                case NotificationCenter::Level::Info:
                default:
                    return {kInfoColor, ""};
            }
        }
    } // namespace

    NotificationCenter::NotificationCenter(std::string id) : panelId(std::move(id)) {}

    NotificationCenter::~NotificationCenter() {
        lumina::core::registerWithCurrentParent(build());
    }

    NotificationCenter& NotificationCenter::push(std::string text, Level level, std::chrono::milliseconds duration) {
        entries.push_back(Entry{
            .sequenceId = nextSequenceId++,
            .text = std::move(text),
            .level = level,
            .expiresAt = std::chrono::steady_clock::now() + duration,
        });
        return *this;
    }

    NotificationCenter& NotificationCenter::sweep(std::chrono::steady_clock::time_point now) {
        std::erase_if(entries, [now](const Entry& entry) { return entry.expiresAt <= now; });
        return *this;
    }

    lumina::core::VNode NotificationCenter::build() const {
        // Fixed to the viewport's top-right corner, same position:fixed
        // approach Dialog.cpp's overlay uses. z-index 1100, one above
        // Dialog's 1000, so a toast stays visible even while a modal is
        // open. pointer-events:none on the stack itself (so it never
        // blocks clicks in the empty space around toasts), re-enabled
        // per-toast below so a toast's own interactive content still
        // receives them.
        std::string css =
            "position:fixed;top:16px;right:16px;z-index:1100;display:flex;"
            "flex-direction:column;gap:8px;max-width:320px;pointer-events:none;" +
            lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + panelId + "\" class=\"lumina-notification-center\" style=\"" +
                            lumina::core::escapeHtml(css) + "\"" + customAttributes.toHtml() + ">";

        lumina::core::VNode container(panelId, {});
        for (const auto& entry : entries) {
            const std::string toastId = panelId + "-toast-" + std::to_string(entry.sequenceId);
            const auto [accent, prefix] = accentFor(entry.level);
            std::string toastCss = std::format(
                "pointer-events:auto;background:rgba(30,30,34,0.96);color:#f4f4f5;"
                "border-left:4px solid {};border-radius:8px;padding:10px 14px;"
                "box-shadow:0 2px 10px rgba(0,0,0,0.35);",
                accent.toCss());
            std::string toastHtml =
                "<div id=\"" + toastId + "\" style=\"" + lumina::core::escapeHtml(toastCss) + "\">" +
                (prefix.empty() ? "" : "<strong style=\"color:" + accent.toCss() + ";\">" +
                                            lumina::core::escapeHtml(prefix) + "</strong>") +
                lumina::core::escapeHtml(entry.text) + "</div>";

            lumina::core::VNode toastNode(toastId, toastHtml);
            toastNode.setOwnStyle(toastCss);
            html += toastHtml;
            container.addChild(std::move(toastNode));
        }
        html += "</div>";

        container.setOutput(html);
        container.setOwnStyle(css);
        container.setOwnAttributes(customAttributes.getEntries());
        return container;
    }
} // widgets
// lumina
