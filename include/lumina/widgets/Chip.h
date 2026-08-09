//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_CHIP_H
#define PROJECT_CHIP_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A compact pill-shaped tag, optionally removable. Structurally close
    // to Badge (see its doc comment for the same "own widget for the
    // default look" reasoning), but interactive when `removable` is set:
    // an "x" button reports a "click" back to the server.
    class Chip {
        public:
            Chip(std::string id, std::string text, bool removable = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Chip();

            // Overrides what the remove button reports on click, so many
            // chips can share one server-side handler -- the same
            // shared-target/own-value pattern RadioGroup and Tabs already
            // use (see their doc comments): every chip in a group calls
            // this with the *group's* id and this chip's own distinguishing
            // value (e.g. a tag name), and one handler registered against
            // that group id receives whichever chip's value was clicked.
            // If never called, the remove button reports this chip's own
            // id as the target with no value -- fine for one standalone
            // chip with its own dedicated handler.
            Chip& setRemoveTarget(std::string targetId, std::string reportedValue);

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this chip's own id
            // -- see Button::on()'s doc comment for the full explanation.
            // Only takes effect for the default (non-grouped) remove
            // target -- if setRemoveTarget() was called, the remove
            // button reports against *that* id instead, and the handler
            // belongs on whatever widget owns that id, not here.
            Chip& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Chip& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string text;
            bool removable;
            std::string removeTargetId;
            std::string removeValue;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_CHIP_H
