//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_TABS_H
#define PROJECT_TABS_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A tab strip with one visible panel at a time. Server-driven: clicking
    // a tab sends a "click" event, the server updates the active tab and
    // re-renders, and only the active tab's content is sent to the client
    // -- switching tabs is a round trip, not a client-side toggle.
    //
    // Tab headers render as <button value="tabId" data-lumina-event="click"
    // data-lumina-target="thisTabsId">, the same shared-target pattern
    // RadioGroup uses.
    //
    // The header row and the active panel are two separate children with
    // stable ids ("{id}-header", "{id}-panel"). Only the panel's child (the
    // active tab's content) changes identity on switch, so the diff engine
    // sees a scoped remove/add pair, not a full-widget replace.
    class Tabs {
        public:
            Tabs(std::string id, std::string activeTabId);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Tabs();

            // Registers a tab. `content` is only sent to the client while
            // this tab is active; switching back re-fetches it from the
            // server.
            Tabs& addTab(std::string tabId, std::string label, lumina::core::VNode content);

            const std::string& getActiveTabId() const { return activeTabId; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this tab strip's id.
            // Every tab header reports its own tabId as the value, so one
            // .onClick() covers every tab.
            Tabs& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Tabs& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            struct Tab {
                std::string tabId;
                std::string label;
                lumina::core::VNode content;
            };

            std::string id;
            std::string activeTabId;
            std::vector<Tab> tabs;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TABS_H
