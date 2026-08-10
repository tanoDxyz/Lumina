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
    // Two panes side by side (or stacked), with a draggable handle
    // between them that resizes both -- the second widget built on the
    // pointer-drag primitive (see Knob.h's own top comment for the
    // first, and www/index.html's own doc comment on data-lumina-drag
    // for the primitive itself).
    //
    // Like Expansion/Dialog/Tabs, each pane's content is a caller-built
    // VNode (see setFirstPane()/setSecondPane()), not a builder-DSL body
    // -- same "a widget with a fixed number of content slots takes
    // pre-built VNodes" shape those three already establish.
    //
    // `widthPx`/`heightPx` are both fixed, caller-supplied pixel sizes
    // (same "explicit dimensions, not measured from the DOM" stance
    // Knob/Gauge/LiveChart already take) -- not a cosmetic choice here:
    // the *split axis* size doubles as the denominator in
    // ratioForPosition()'s own math, so it has to be a number the server
    // actually knows, not something inferred from CSS/flex layout the
    // server has no visibility into.
    //
    // The handle is deliberately its own separate, narrow element (see
    // build()) rather than the whole splitter being draggable -- a drag
    // starting inside a pane's own content (selecting text, dragging a
    // Knob that happens to live in one pane, ...) must never be mistaken
    // for a resize gesture. But the handle's own on-screen position also
    // *shifts* every time a "drag" report commits a new ratio and
    // triggers a re-render, mid-gesture -- unlike Knob's SVG, which
    // never moves or resizes as a side effect of the gesture it's
    // reporting -- so build() marks the handle with
    // `data-lumina-drag-relative-to` pointing at this splitter's own
    // *outer* container instead (fixed-size for the gesture's whole
    // duration) rather than letting the primitive default to measuring
    // against the handle itself. See www/index.html's own doc comment on
    // data-lumina-drag for the primitive-level reasoning, and
    // ratioForPosition()'s own doc comment for what this buys: an
    // absolute, idempotent calculation, the same property Knob's own
    // valueForPointerPosition() has, instead of an incremental one that
    // silently double-counts if two reports for the same movement race.
    class Splitter {
        public:
            enum class Orientation { Horizontal, Vertical };

            // Fixed handle thickness, in px -- exposed as a public
            // constant (not a constructor parameter) because both
            // build() and ratioForPosition() need to agree on the exact
            // same number, and a caller-suppliable value that has to be
            // threaded through both call sites separately is just one
            // more way for the two to quietly drift out of sync.
            static constexpr float kHandleSizePx = 8.0f;

            // `ratio` is the fraction (clamped into [minRatio, maxRatio]
            // by build(), never stored pre-clamped -- see its own doc
            // comment) of `widthPx` (Horizontal) or `heightPx` (Vertical)
            // the *first* pane occupies; caller-owned, same "caller owns
            // state" stance every other widget here takes. `minRatio`/
            // `maxRatio` keep either pane from being dragged down to
            // nothing -- both ratioForPosition() and build() honor them,
            // so a caller can't accidentally end up with a handle stuck
            // at the very edge with no way to drag it back.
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

            // Registers `handler` for `eventName` on this splitter's own
            // id -- see Button::on()'s doc comment for the full
            // explanation. `eventName` is one of "dragstart"/"drag"/
            // "dragend" (see Knob.h's own top comment for what each one
            // means); a splitter has no meaningful click of its own.
            Splitter& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            Splitter& onDragStart(lumina::core::EventRouter::Handler handler) {
                return on("dragstart", std::move(handler));
            }
            // Safe to wire the identical ratioForPosition()-based handler
            // to both "drag" and "dragend" -- see splitter_example.cpp --
            // the same way Knob wires its own handler to both, now that
            // ratioForPosition() computes an absolute result each time
            // rather than an increment on whatever the previous call left
            // behind.
            Splitter& onDrag(lumina::core::EventRouter::Handler handler) { return on("drag", std::move(handler)); }
            Splitter& onDragEnd(lumina::core::EventRouter::Handler handler) {
                return on("dragend", std::move(handler));
            }

            // Maps a drag payload's already-parsed offset (the pointer's
            // position along the split axis, measured against this
            // splitter's own *outer container* -- see build()'s own
            // `data-lumina-drag-relative-to` and this class's own top
            // comment for why the container, not the handle, is the
            // measuring stick -- the "x" half of a Horizontal splitter's
            // "x,y" payload, or "y" for Vertical; parsing "x,y" itself is
            // one line of application code, the same "caller does the
            // one-line parse" stance Calendar's own onNavigate()/
            // "YYYY-MM" value and Knob's own valueForPointerPosition()
            // already take) to a new ratio.
            //
            // Absolute, not incremental -- `positionAlongAxis` is already
            // "how far into the container is the pointer," so this is
            // simply that divided by the container size, clamped. No
            // `currentRatio` parameter at all: unlike an increment, this
            // needs no prior state to be correct, which is exactly what
            // makes it safe to call redundantly (see onDrag()'s own doc
            // comment) the way Knob::valueForPointerPosition() already
            // is -- two calls carrying the same pointer position, however
            // many renders apart, always produce the same ratio.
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
