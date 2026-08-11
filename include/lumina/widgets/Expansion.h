//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_EXPANSION_H
#define PROJECT_EXPANSION_H
#include <optional>
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A collapsible section: a clickable header (chevron shows state) and
    // a body shown only while expanded. Server-driven like Tabs -- the
    // header reports a "click" (toggle is its only meaning), the server
    // flips its State<bool> and re-renders; the body is only sent to the
    // client while expanded, not hidden-but-present via CSS.
    class Expansion {
        public:
            Expansion(std::string id, std::string title, bool expanded = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Expansion();

            // Replaces the body content. No effect while collapsed -- the
            // body isn't sent to the client until expanded.
            Expansion& setContent(lumina::core::VNode content);

            bool isExpanded() const { return expanded; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this section's own
            // id -- see Button::on()'s doc comment.
            Expansion& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Expansion& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string title;
            bool expanded;
            std::optional<lumina::core::VNode> content;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_EXPANSION_H
