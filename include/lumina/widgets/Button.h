//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_BUTTON_H
#define PROJECT_BUTTON_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A clickable button widget. Renders to a single <button> element.
    //
    // `data-lumina-event="click"` reports a click to the server as
    // {"event": "click", "target": id}, routed by Server::onMessage/
    // EventRouter to whatever handler was registered for this button's id.
    class Button {
        public:
            Button(std::string id, std::string label);

            // Registers this button's build() output with whatever
            // builder-body parent (Row/Column/Card) is active when this
            // Button goes out of scope -- see lumina/core/Builder.h.
            // A no-op outside an active builder scope, so building a
            // Button explicitly (`Button b(...); auto node = b.build();`)
            // is unaffected.
            ~Button();

            const std::string& getId() const { return id; }
            const std::string& getLabel() const { return label; }

            // Changes the label. Does not re-render -- call build() again
            // afterward to reflect the change. Returns *this so it chains,
            // e.g. `Button("id", "").setLabel("Go")`.
            Button& setLabel(std::string newLabel);

            // This button's visual properties -- see lumina::style::Style.
            // Unset fields fall back to www/index.html's base `button`
            // rule via normal CSS cascade, so there's no need to set
            // every field for a reasonable default look.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Arbitrary extra HTML attributes (aria-label, title,
            // tabindex, data-testid, ...) beyond what Style covers.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this button's own id
            // with whatever Server is currently running -- lets the
            // handler live right where the button is declared instead of
            // a separate `server.events().on(...)` call. A no-op before
            // any Server exists. Safe to call on every render: the same
            // (id, eventName) just replaces the previous handler.
            Button& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Button& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            // Produces the VNode for this button's current state.
            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string label;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_BUTTON_H
