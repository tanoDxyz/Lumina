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
    // to Badge, but interactive when `removable` is set: an "x" button
    // reports a "click" back to the server.
    class Chip {
        public:
            Chip(std::string id, std::string text, bool removable = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Chip();

            // Overrides what the remove button reports on click, so many
            // chips can share one handler -- same shared-target/own-value
            // pattern as RadioGroup/Tabs. Call with the group's id and
            // this chip's distinguishing value; one handler on that group
            // id then receives whichever chip was clicked. If never
            // called, the button reports this chip's own id with no
            // value -- fine for a standalone chip.
            Chip& setRemoveTarget(std::string targetId, std::string reportedValue);

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this chip's own id
            // -- see Button::on(). Only takes effect for the default
            // (non-grouped) remove target; if setRemoveTarget() was
            // called, the handler belongs on whatever widget owns that
            // id instead.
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
