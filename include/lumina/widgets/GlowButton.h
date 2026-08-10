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
    // catalog's own source -- it never includes, subclasses, or otherwise
    // touches Button.h/Button.cpp. Everything it uses to report clicks
    // back to the server (`data-lumina-event="click"`,
    // registerHandlerWithCurrentEventRouter()) is the same *public* wire
    // protocol Button.cpp itself relies on, not something reserved for
    // built-in widgets -- see glow_button_example.cpp for the from-
    // scratch narrative version of this comment.
    //
    // Visually: an outlined pill (no fill, unlike Button's solid
    // gradient) with a soft glow in `glowColor`, optionally pulsing.
    // `.lumina-glow-button`/`.lumina-glow-button-pulse` in www/index.html
    // own the one thing inline style genuinely can't express -- the
    // pulse `@keyframes` -- same split Spinner's own spin animation uses
    // (see Spinner.h). The glow itself is plain CSS: `box-shadow: ...
    // currentColor`, so it automatically tracks whatever `color` this
    // button ends up with -- `glowColor` by default, or
    // `style().textColor` if a caller sets one, same "currentColor
    // inherits/overrides for free" reasoning Chart's SVG chrome uses.
    class GlowButton {
        public:
            GlowButton(std::string id, std::string label,
                       lumina::style::Color glowColor = lumina::style::Color::rgb(0x4c, 0xe0, 0xd8));

            // See Button::~Button()'s doc comment -- same builder-DSL
            // auto-attach mechanism. Nothing about it is Button-specific;
            // it's registerWithCurrentParent(), a free function any
            // widget's destructor can call.
            ~GlowButton();

            // Whether the glow pulses (a breathing box-shadow animation)
            // or stays static. Off by default -- a page with several
            // pulsing buttons at once reads as busy, not lively.
            GlowButton& setPulse(bool pulse) { pulsing = pulse; return *this; }

            GlowButton& setGlowColor(lumina::style::Color color) { glowColor = color; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // See Button::on()'s doc comment -- identical mechanism,
            // copied here rather than shared, because there is currently
            // nothing *to* share it from: every widget in this catalog
            // (built-in or not) spells this same four-line method out by
            // hand. See this session's own R&D note (if one landed) on
            // whether that's worth changing.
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
