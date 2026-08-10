//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Timeline.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Same categorical palette Chart.cpp's own defaultSeriesColor()
        // uses, duplicated rather than shared -- see LiveChart.cpp's own
        // copy of this for the "why duplicate seven lines of pure data"
        // reasoning, identical here.
        lumina::style::Color defaultEntryColor(std::size_t index) {
            static const lumina::style::Color palette[] = {
                lumina::style::Color::rgb(0x4c, 0x8d, 0xff), // blue
                lumina::style::Color::rgb(0x5c, 0xb8, 0x5c), // green
                lumina::style::Color::rgb(0xee, 0xae, 0x5c), // amber
                lumina::style::Color::rgb(0xe0, 0x5a, 0x5a), // red
                lumina::style::Color::rgb(0xa8, 0x7a, 0xd0), // purple
                lumina::style::Color::rgb(0x4a, 0xc0, 0xc0), // teal
            };
            constexpr std::size_t count = sizeof(palette) / sizeof(palette[0]);
            return palette[index % count];
        }
    } // namespace

    Timeline::Timeline(std::string id) : id(std::move(id)) {}

    Timeline::~Timeline() {
        lumina::core::registerWithCurrentParent(build());
    }

    Timeline& Timeline::addEntry(Entry entry) {
        entries.push_back(std::move(entry));
        return *this;
    }

    lumina::core::VNode Timeline::build() const {
        std::string html = "<div id=\"" + id + "\" class=\"lumina-timeline\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";

        lumina::core::VNode node(id, {});
        for (std::size_t i = 0; i < entries.size(); ++i) {
            const auto& entry = entries[i];
            const std::string entryId = id + "-entry-" + entry.id;
            const bool isLast = i + 1 == entries.size();
            const auto color = entry.color ? *entry.color : defaultEntryColor(i);

            // A continuous connector line down the left edge is just a
            // border-left on every entry but the last -- consecutive
            // entries' borders touch, reading as one unbroken line,
            // without any flex-stretch math to keep in sync with each
            // entry's actual (variable, description-dependent) height.
            // The dot sits on top of that line via a small negative
            // left offset that centers a 10px dot on a 2px border.
            std::string entryHtml = std::format(
                "<div id=\"{}\" style=\"position:relative;padding:0 0 {}px 22px;{}\">",
                entryId, isLast ? 0.0f : 20.0f,
                isLast ? "" : "border-left:2px solid rgba(128,128,128,0.3);");
            entryHtml += std::format(
                "<div style=\"position:absolute;left:-6px;top:2px;width:10px;height:10px;"
                "border-radius:50%;background:{};\"></div>",
                color.toCss());
            entryHtml += "<div style=\"font-weight:600;\">" + lumina::core::escapeHtml(entry.title) + "</div>";
            entryHtml += "<div style=\"opacity:0.6;font-size:12px;margin-top:1px;\">" +
                          lumina::core::escapeHtml(entry.timestamp) + "</div>";
            if (!entry.description.empty()) {
                entryHtml += "<div style=\"opacity:0.85;margin-top:4px;\">" +
                             lumina::core::escapeHtml(entry.description) + "</div>";
            }
            entryHtml += "</div>";

            html += entryHtml;
            node.addChild(lumina::core::VNode(entryId, entryHtml));
        }

        html += "</div>";
        node.setOutput(html);
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        return node;
    }
} // widgets
// lumina
