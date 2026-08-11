//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_GLOWBUTTON_H
#define PROJECT_GLOWBUTTON_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A worked example of a custom widget built entirely outside this
    // catalog -- it never touches Button.h/Button.cpp. It reports clicks
    // to the server the same way Button does, via the public wire
    // protocol (`data-lumina-event="click"`,
    // registerHandlerWithCurrentEventRouter()). See
    // glow_button_example.cpp for the full from-scratch walkthrough.
    //
    // Visually: an outlined pill (no fill, unlike Button's solid
    // gradient) with a soft glow in `glowColor`, optionally pulsing. The
    // pulse `@keyframes` live in www/index.html's
    // `.lumina-glow-button-pulse` (inline style can't express keyframes).
    // The glow itself is `box-shadow: ... currentColor`, so it tracks
    // whatever `color` this button has -- `glowColor` by default, or
    // `style().textColor` if a caller sets one.
    class GlowButton {
        public:
            GlowButton(std::string id, std::string label,
                       lumina::style::Color glowColor = lumina::style::Color::rgb(0x4c, 0xe0, 0xd8));

            // Same builder-DSL auto-attach mechanism as Button::~Button()
            // -- calls registerWithCurrentParent().
            ~GlowButton();

            // Whether the glow pulses or stays static. Off by default --
            // several pulsing buttons at once reads as busy, not lively.
            GlowButton& setPulse(bool pulse) { pulsing = pulse; return *this; }

            GlowButton& setGlowColor(lumina::style::Color color) { glowColor = color; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Same mechanism as Button::on() -- duplicated by hand since
            // there's currently no shared base widget to put it in.
            GlowButton& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            GlowButton& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string label;
            lumina::style::Color glowColor;
            bool pulsing = false;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_GLOWBUTTON_H
