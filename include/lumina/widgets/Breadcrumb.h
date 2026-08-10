//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_BREADCRUMB_H
#define PROJECT_BREADCRUMB_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A clickable path trail -- every segment but the last is a link
    // (reporting its id back via one shared target, the same
    // "<button value=segmentId>" mechanism Tabs/RadioGroup use); the
    // last segment renders as plain, non-interactive text, since it's
    // where the reader already is -- there's nothing to navigate *to* by
    // clicking the page you're currently on.
    //
    // Past `maxVisible` segments, the middle collapses into a single
    // "…" marker: the first segment plus the last (maxVisible - 1) stay
    // visible, which is what keeps the segment closest to "where you
    // are" (the tail) intact while still showing the trail's root. The
    // collapsed segments themselves aren't clickable (there's no single
    // id a click on "…" could report) -- same "shows less, not wrong"
    // tradeoff Chart's own label-thinning takes when there's more data
    // than room to show it.
    class Breadcrumb {
        public:
            struct Segment {
                std::string id;
                std::string label;
            };

            // `maxVisible` is clamped to at least 2 -- collapsing down to
            // "first segment + ellipsis + tail" needs at least a first
            // and one tail segment to mean anything.
            explicit Breadcrumb(std::string id, int maxVisible = 4);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Breadcrumb();

            // Appends one segment to the end of the trail.
            Breadcrumb& addSegment(Segment segment);

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this breadcrumb's
            // own id -- see Button::on()'s doc comment for the full
            // explanation.
            Breadcrumb& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Fired when a non-current segment is clicked; `value` is
            // that segment's id.
            Breadcrumb& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<Segment> segments;
            int maxVisible;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_BREADCRUMB_H
