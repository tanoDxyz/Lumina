//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_SPLITTER_H
#define PROJECT_SPLITTER_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // Two panes side by side (or stacked) with a draggable handle between
    // them that resizes both.
    //
    // Each pane's content is a caller-built VNode (setFirstPane()/
    // setSecondPane()), not a builder-DSL body. `widthPx`/`heightPx` are
    // fixed, caller-supplied pixel sizes -- not just cosmetic: the split
    // axis size is also the denominator in ratioForPosition()'s math, so
    // it must be a number the server actually knows.
    //
    // The handle is its own separate, narrow element (not the whole
    // splitter draggable), so a drag starting inside a pane's own content
    // is never mistaken for a resize. The handle's on-screen position
    // shifts every time a drag commits a new ratio and re-renders, so
    // build() marks it with data-lumina-drag-relative-to pointing at the
    // splitter's own outer container (fixed for the gesture's duration)
    // instead of the handle itself. This is what makes ratioForPosition()
    // an absolute, idempotent calculation rather than an incremental one
    // that could double-count.
    class Splitter {
        public:
            enum class Orientation { Horizontal, Vertical };

            // Fixed handle thickness, in px -- a constant (not a
            // constructor parameter) so build() and ratioForPosition()
            // can't drift out of sync on the value.
            static constexpr float kHandleSizePx = 8.0f;

            // `ratio` is the fraction of `widthPx` (Horizontal) or
            // `heightPx` (Vertical) the first pane occupies; caller-owned,
            // clamped into [minRatio, maxRatio] by build() (never stored
            // pre-clamped). minRatio/maxRatio keep either pane from being
            // dragged down to nothing.
            Splitter(std::string id, double ratio, float widthPx, float heightPx,
                     Orientation orientation = Orientation::Horizontal, double minRatio = 0.1,
                     double maxRatio = 0.9);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Splitter();

            Splitter& setFirstPane(lumina::core::VNode content) {
                firstPane = std::move(content);
                return *this;
            }
            Splitter& setSecondPane(lumina::core::VNode content) {
                secondPane = std::move(content);
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this splitter's id
            // -- see Button::on(). `eventName` is one of "dragstart"/
            // "drag"/"dragend"; a splitter has no meaningful click.
            Splitter& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            Splitter& onDragStart(lumina::core::EventRouter::Handler handler) {
                return on("dragstart", std::move(handler));
            }
            // Safe to wire the same ratioForPosition()-based handler to
            // both "drag" and "dragend" -- see splitter_example.cpp --
            // since ratioForPosition() is absolute, not incremental.
            Splitter& onDrag(lumina::core::EventRouter::Handler handler) { return on("drag", std::move(handler)); }
            Splitter& onDragEnd(lumina::core::EventRouter::Handler handler) {
                return on("dragend", std::move(handler));
            }

            // Maps a drag payload's offset (pointer position along the
            // split axis, measured against the splitter's outer
            // container -- the "x" half of a Horizontal splitter's "x,y"
            // payload, or "y" for Vertical; parsing "x,y" is one line of
            // application code) to a new ratio.
            //
            // Absolute, not incremental: just positionAlongAxis divided
            // by container size, clamped. No `currentRatio` parameter --
            // needs no prior state, so calling it redundantly with the
            // same pointer position always produces the same ratio.
            static double ratioForPosition(double positionAlongAxis, float containerSizePx, double minRatio,
                                            double maxRatio);

            lumina::core::VNode build() const;

        private:
            std::string id;
            double ratio;
            float widthPx;
            float heightPx;
            Orientation orientation;
            double minRatio;
            double maxRatio;
            lumina::core::VNode firstPane;
            lumina::core::VNode secondPane;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_SPLITTER_H
