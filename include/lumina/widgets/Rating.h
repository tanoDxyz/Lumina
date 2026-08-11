//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_RATING_H
#define PROJECT_RATING_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A click-to-set star rating -- `maxStars` buttons, filled up to
    // `value`. Reports which star was clicked, same shared-target-id
    // pattern as Tabs/RadioGroup.
    //
    // Hover preview (stars 1..K light up on hovering star K) is pure CSS
    // (see www/index.html's `.lumina-rating-star` rules) -- no round trip
    // until an actual click.
    class Rating {
        public:
            // `value` is expected in [0, maxStars]; 0 means no rating set.
            // Out-of-range values aren't validated, but rendering clamps
            // which stars show as filled.
            explicit Rating(std::string id, int value = 0, int maxStars = 5);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Rating();

            int getValue() const { return value; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this rating's own id
            // -- see Button::on()'s doc comment for the full explanation.
            Rating& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Fired when a star is clicked; `value` is its 1-based
            // position ("1".."maxStars"). Handlers typically std::stoi it
            // into a State<int>.
            Rating& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            int value;
            int maxStars;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_RATING_H
