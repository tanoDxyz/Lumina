//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_KNOB_H
#define PROJECT_KNOB_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A rotary single-value input -- click-and-drag around a circular
    // track to set `value` within [min, max], the same role Slider plays
    // for a linear track. Uses the pointer-drag primitive (see
    // www/index.html's data-lumina-drag); everything else in this
    // catalog reports click/change/scroll, never a continuous gesture.
    //
    // Purely an input control: no built-in numeric readout (pair it with
    // a Label). No native rotary input exists, so this renders its own
    // SVG (same family as Chart/LiveChart/Gauge) and reports position,
    // not a native `change` value.
    //
    // The draggable range sweeps 270 degrees -- -135 (bottom-left, `min`)
    // through 0 (top) to +135 (bottom-right, `max`) -- leaving a 90-degree
    // dead zone at the bottom so a drag past either end clamps there
    // instead of wrapping to the opposite value.
    //
    // Reports "dragstart"/"drag"/"dragend" (see .on()), each with `value`
    // = "<x>,<y>" -- the pointer's position relative to this knob's own
    // top-left corner. This class doesn't parse that string itself (the
    // caller does); it does own the angle math that turns a parsed
    // (x, y) into a value, via the static valueForPointerPosition() below.
    class Knob {
        public:
            Knob(std::string id, double value, double min = 0.0, double max = 100.0, float widthPx = 64.0f,
                 float heightPx = 64.0f);

            // Same builder-DSL auto-attach mechanism as Chart::~Chart().
            ~Knob();

            double getValue() const { return value; }
            Knob& setValue(double newValue) { value = newValue; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` (see Button::on()).
            // Typically one of "dragstart"/"drag"/"dragend"; a knob has
            // no meaningful click of its own.
            Knob& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            Knob& onDragStart(lumina::core::EventRouter::Handler handler) {
                return on("dragstart", std::move(handler));
            }
            Knob& onDrag(lumina::core::EventRouter::Handler handler) { return on("drag", std::move(handler)); }
            Knob& onDragEnd(lumina::core::EventRouter::Handler handler) {
                return on("dragend", std::move(handler));
            }

            // Maps a drag payload's (x, y) -- relative to this knob's own
            // top-left corner, in the same space widthPx/heightPx use --
            // to a value in [min, max]. A free function of plain doubles,
            // not a member, since it doesn't depend on the knob's current
            // value.
            static double valueForPointerPosition(
                double x, double y, double widthPx, double heightPx, double min, double max);

            lumina::core::VNode build() const;

        private:
            std::string id;
            double value;
            double min;
            double max;
            float widthPx;
            float heightPx;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_KNOB_H
