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
    // A click-to-set star rating -- `maxStars` buttons, filled up to the
    // current `value`, reporting which star was clicked the same
    // "<button value=N> sharing one target id" way Tabs/RadioGroup do
    // (see Tabs.h's own doc comment for the mechanism).
    //
    // Hover preview -- seeing stars 1..K light up while hovering star K,
    // before committing to a click -- is free, real CSS (:hover plus a
    // general-sibling-combinator trick, see www/index.html's
    // `.lumina-rating-star` rules), not anything server-rendered: no
    // round trip happens until an actual click reports a new value. This
    // is the same "a real :hover/@keyframes rule inline style can't
    // express" reasoning Tooltip's show/hide and Spinner's animation
    // already rely on.
    class Rating {
        public:
            // `value` is expected in [0, maxStars] -- 0 means "no rating
            // set yet," rendering every star unfilled. An out-of-range
            // value is a caller mistake (same trust level as ProgressBar's
            // own unclamped input) but rendering still clamps which stars
            // look filled so a stray value can't fill a star that isn't
            // there or leave the display looking inconsistent.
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

            // Fired when a star is clicked; `value` is that star's
            // 1-based position ("1".."maxStars") -- the application sets
            // its own State<int> to whatever `std::stoi(value)` gives,
            // same as any other click-reports-a-value widget in this
            // catalog.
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
