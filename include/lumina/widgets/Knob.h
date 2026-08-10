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
    // for a linear track. The first (and, at time of writing, only)
    // consumer of the pointer-drag primitive (see www/index.html's own
    // doc comment on data-lumina-drag) -- everything else in this catalog
    // reports click/change/scroll, never a continuous gesture.
    //
    // Like Slider, this is purely an input control: no built-in numeric
    // readout (pair it with a Label the way slider_example.cpp does).
    // Unlike Slider, there's no native `<input type="range">` for a
    // rotary control to delegate to, so this renders its own SVG (same
    // "plain SVG generated server-side" family as Chart/LiveChart/Gauge)
    // and reports position, not a native `change` value.
    //
    // The draggable range sweeps 270 degrees -- -135 (bottom-left, `min`)
    // through 0 (top) to +135 (bottom-right, `max`) -- leaving a 90-degree
    // dead zone at the bottom so `min` and `max` are never adjacent; a
    // drag that overshoots past either end simply clamps there rather
    // than risking an accidental wrap to the opposite value. Same
    // sweep the rendered track/arc/needle in build() uses, so what's
    // draggable and what's drawn always agree.
    //
    // Reports "dragstart"/"drag"/"dragend" (see .on()), each with `value`
    // = "<x>,<y>" -- the pointer's position relative to *this knob's own*
    // top-left corner (0,0 .. widthPx,heightPx), exactly what
    // www/index.html's data-lumina-drag reporting sends. This class
    // never parses that string itself (splitting "x,y" is one line of
    // application code, the same "caller does the one-line parse" stance
    // Calendar's own onNavigate()/"YYYY-MM" value takes) -- it does own
    // the angle math that turns a parsed (x, y) into a value, via the
    // static valueForPointerPosition() below, since getting that math
    // right (atan2, the dead zone, clamping) is exactly the fiddly part
    // worth not asking every caller to reimplement.
    class Knob {
        public:
            Knob(std::string id, double value, double min = 0.0, double max = 100.0, float widthPx = 64.0f,
                 float heightPx = 64.0f);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Knob();

            double getValue() const { return value; }
            Knob& setValue(double newValue) { value = newValue; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this knob's own id --
            // see Button::on()'s doc comment for the full explanation.
            // `eventName` is one of "dragstart"/"drag"/"dragend" (see this
            // class's own top comment); nothing stops registering for
            // "click" too, but a knob has no meaningful click of its own.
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

            // Maps a drag payload's already-parsed (x, y) -- position
            // relative to this knob's own top-left corner, the same
            // space `widthPx`/`heightPx` are measured in -- to a value in
            // [min, max]. A free function of plain doubles, not a member
            // reading `this->value`, deliberately: it's a pure
            // coordinate -> value mapping with no dependency on the
            // knob's *current* value, callable from a handler with only
            // the numbers the drag payload and this knob's own
            // construction already provided.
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
