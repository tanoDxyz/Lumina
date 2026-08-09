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
    // `data-lumina-event="click"` reports a click back to the server as
    // {"event": "click", "target": id} (see www/index.html's send logic
    // and Server::onMessage/EventRouter, which route it to whatever
    // handler was registered for this button's id).
    class Button {
        public:
            Button(std::string id, std::string label);

            // Registers this button's build() output with whatever
            // builder-body parent (Row/Column/Card's Props+lambda
            // constructor) is active when this Button goes out of scope
            // -- see lumina/core/Builder.h. A no-op outside any active
            // builder scope, so building a Button the traditional,
            // explicit way (`Button b(...); auto node = b.build();`) is
            // completely unaffected.
            ~Button();

            const std::string& getId() const { return id; }
            const std::string& getLabel() const { return label; }

            // Changes the label. Does not re-render -- call build() again
            // afterward (and diff the result against the previous VNode)
            // to actually reflect the change. Returns *this so it chains
            // with the rest of this class's setters, e.g. inside a
            // builder body: `Button("id", "").setLabel("Go").setLabel(...)`.
            Button& setLabel(std::string newLabel);

            // This button's visual properties -- see lumina::style::Style.
            // Unset fields fall back to whatever www/index.html's base
            // `button { ... }` rule provides; real CSS inheritance/cascade
            // rules apply exactly as they would to any other element, so
            // there's no need to set every field here just to get a
            // reasonable default look.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Arbitrary extra HTML attributes (aria-label, title,
            // tabindex, data-testid, ...) beyond what Style covers -- see
            // lumina::style::Attributes for what this can and can't be
            // used for.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this button's own id
            // with whatever Server is currently running -- the optional
            // alternative to a separate, disconnected
            // `server.events().on(id, eventName, handler)` call: the
            // handler lives right where the button itself is declared,
            // and there's no id string to keep in sync by hand between
            // the two. A no-op before any Server exists (e.g. a
            // standalone test) -- see
            // lumina::core::registerHandlerWithCurrentEventRouter()'s doc
            // comment. Re-runs on every render (this method call is part
            // of buildUi(), which runs fresh every time); harmless, since
            // registering the same (id, eventName) again just replaces
            // the handler -- see EventRouter::on().
            Button& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)` -- a Button only
            // ever reports one event, so spelling out the name at every
            // call site is pure noise.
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
