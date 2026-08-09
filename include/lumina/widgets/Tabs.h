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
    // A tab strip with one visible panel at a time. Server-driven, same
    // philosophy as everything else in Lumina: clicking a tab reports back
    // to the server (a "click" event, same channel as a Button), the
    // server updates which tab is active and re-renders, and only the
    // active tab's content is ever sent to the client -- switching tabs is
    // a round trip, not an instant client-side toggle. See main.cpp for
    // the wiring (a State<std::string> holding the active tab id).
    //
    // Tab headers render as <button value="tabId" data-lumina-event=
    // "click" data-lumina-target="thisTabsId">, reusing the exact
    // mechanism RadioGroup already established for "many elements, one
    // logical target, the clicked one's own value is what matters" --
    // see RadioGroup's doc comment. No client-side changes were needed to
    // support this.
    //
    // Structurally, the header row and the active panel are two separate
    // children of this widget's own VNode, each with a stable id
    // ("{id}-header", "{id}-panel") that never changes across tab
    // switches -- only the panel's *own child* (the active tab's content,
    // keyed by that tab's id) changes identity when the active tab
    // changes, so the diff engine sees a clean remove-old-content/add-
    // new-content pair scoped to the panel, not a full-widget replace.
    class Tabs {
        public:
            Tabs(std::string id, std::string activeTabId);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Tabs();

            // Registers a tab. `content` is only ever sent to the client
            // while this tab is the active one -- an inactive tab's
            // content isn't held anywhere client-side to swap back in
            // instantly; switching back re-fetches it via the normal
            // server round trip.
            Tabs& addTab(std::string tabId, std::string label, lumina::core::VNode content);

            const std::string& getActiveTabId() const { return activeTabId; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this tab strip's own
            // id -- see Button::on()'s doc comment for the full
            // explanation. Every tab header reports its own tabId as the
            // value against this same id (see the class doc comment
            // above), so one .onClick() covers however many tabs exist.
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
