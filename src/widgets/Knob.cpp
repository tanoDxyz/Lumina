//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Knob.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Same "{:.6g}" reasoning as Chart.cpp's/Gauge.cpp's own num() --
        // SVG coordinates only ever need a handful of significant digits.
        std::string num(double value) {
            return std::format("{:.6g}", value);
        }

        struct Point {
            double x;
            double y;
        };

        // `clockDeg`: 0 = 12 o'clock (top), positive = clockwise -- the
        // convention this whole widget (drag input and rendering both)
        // uses, since it's how a person actually thinks about a knob's
        // position ("turned most of the way right"), not how SVG/math
        // angles are conventionally measured. Converts to standard math
        // radians (0 = +x/right, counterclockwise positive) internally,
        // then flips the y term the same way Gauge.cpp's own pointOnArc
        // does, for the same reason: SVG's y grows downward, math's
        // convention assumes it grows upward.
        Point pointAtClockAngle(double cx, double cy, double r, double clockDeg) {
            const double mathRad = (90.0 - clockDeg) * std::numbers::pi / 180.0;
            return {cx + r * std::cos(mathRad), cy - r * std::sin(mathRad)};
        }

        // One stroked arc from `fromClockDeg` to `toClockDeg` (always
        // sweeping clockwise, i.e. `toClockDeg >= fromClockDeg` by the
        // time this is called -- see build()'s own call site). Unlike
        // Gauge's own arcSegment, a knob's sweep can genuinely exceed 180
        // degrees (up to the full 270-degree range), so this computes a
        // real large-arc-flag rather than Gauge's "nudge just under 180
        // and always use flag 0" shortcut, which only worked because
        // Gauge's sweep never exceeds a semicircle.
        std::string arcPath(double cx, double cy, double r, double fromClockDeg, double toClockDeg,
                             const std::string& color, double strokeWidth, double opacity = 1.0) {
            const Point start = pointAtClockAngle(cx, cy, r, fromClockDeg);
            const Point end = pointAtClockAngle(cx, cy, r, toClockDeg);
            const int largeArcFlag = (toClockDeg - fromClockDeg) > 180.0 ? 1 : 0;
            return std::format(
                "<path d=\"M {} {} A {} {} 0 {} 1 {} {}\" fill=\"none\" stroke=\"{}\" stroke-width=\"{}\" "
                "stroke-opacity=\"{}\" stroke-linecap=\"round\"/>",
                num(start.x), num(start.y), num(r), num(r), largeArcFlag, num(end.x), num(end.y), color,
                num(strokeWidth), num(opacity));
        }

        constexpr double kMinClockDeg = -135.0;
        constexpr double kMaxClockDeg = 135.0;
        constexpr double kSweepDeg = kMaxClockDeg - kMinClockDeg; // 270

        double clockAngleForFraction(double fraction) {
            return kMinClockDeg + std::clamp(fraction, 0.0, 1.0) * kSweepDeg;
        }
    } // namespace

    Knob::Knob(std::string id, double value, double min, double max, float widthPx, float heightPx)
        : id(std::move(id)), value(value), min(min), max(max), widthPx(widthPx), heightPx(heightPx) {}

    Knob::~Knob() {
        lumina::core::registerWithCurrentParent(build());
    }

    double Knob::valueForPointerPosition(double x, double y, double widthPx, double heightPx, double min,
                                          double max) {
        const double cx = widthPx / 2.0;
        const double cy = heightPx / 2.0;
        // atan2 in standard math convention -- see pointAtClockAngle's
        // own doc comment for why `-(y - cy)`, not `y - cy`.
        const double mathRad = std::atan2(-(y - cy), x - cx);
        double clockDeg = 90.0 - mathRad * 180.0 / std::numbers::pi;
        // Normalize into (-180, 180] before clamping to the drag range --
        // atan2's own range is already (-180, 180] in math terms, but the
        // 90-degree rotation above can push it just outside that window.
        while (clockDeg > 180.0) clockDeg -= 360.0;
        while (clockDeg <= -180.0) clockDeg += 360.0;
        // The 90-degree dead zone at the bottom (past +135 or before
        // -135) clamps to whichever end is nearer -- see this class's
        // own top comment for why that's the desired behavior, not a
        // wraparound.
        const double clamped = std::clamp(clockDeg, kMinClockDeg, kMaxClockDeg);
        const double fraction = (clamped - kMinClockDeg) / kSweepDeg;
        return min + fraction * (max - min);
    }

    lumina::core::VNode Knob::build() const {
        constexpr double kStrokeWidth = 6.0;
        constexpr double kSidePad = 6.0;

        const double cx = widthPx / 2.0;
        const double cy = heightPx / 2.0;
        const double radius = std::min(widthPx, heightPx) / 2.0 - kSidePad;

        const double range = max > min ? max - min : 1.0; // floored, same as Gauge's own degenerate-range guard
        const double fraction = std::clamp((value - min) / range, 0.0, 1.0);
        const double valueClockDeg = clockAngleForFraction(fraction);

        std::string svg = std::format(
            "<svg id=\"{}\" class=\"lumina-knob\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\" "
            "xmlns=\"http://www.w3.org/2000/svg\" data-lumina-drag=\"1\"",
            id, num(widthPx), num(heightPx), num(widthPx), num(heightPx));
        // touch-action:none stops a touch drag from also scrolling the
        // page underneath it -- without it, a touchscreen's default
        // scroll gesture competes with pointermove for the same
        // gesture, and the browser is free to hand it to scrolling
        // instead (see www/index.html's own pointer-drag doc comment for
        // why this is the one widget in this catalog that needs it).
        std::string css = "touch-action:none;cursor:grab;" + lumina::style::toCss(visualStyle);
        svg += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        svg += customAttributes.toHtml() + ">";

        // Invisible hit area, drawn first (so it sits under everything
        // else) and filled `transparent` rather than `none`: every other
        // shape in this SVG (the track, the value arc, the needle) has
        // `fill="none"`, which under SVG's default `pointer-events:
        // visiblePainted` means only their *stroked outlines* are
        // clickable/draggable -- the knob's own face, everywhere not
        // directly on a thin stroke line, would otherwise silently not
        // respond to a pointerdown at all. `fill="transparent"` still
        // counts as "painted" for hit-testing purposes (unlike `none`),
        // so this one shape makes the whole face draggable. Slightly
        // larger than the visible track (no kSidePad subtracted) --
        // deliberately a bit more forgiving than the visible ring, the
        // same "bigger invisible hit target than the visible art" a
        // touch-friendly control usually wants.
        svg += std::format(
            "<circle cx=\"{}\" cy=\"{}\" r=\"{}\" fill=\"transparent\"/>", num(cx), num(cy),
            num(std::min(widthPx, heightPx) / 2.0));

        // Track: a faint full circle -- the knob's own visual body reads
        // as round even though only the 270-degree range starting at
        // kMinClockDeg is actually draggable (the bottom 90 degrees is a
        // dead zone, not a missing piece of the circle).
        svg += std::format(
            "<circle cx=\"{}\" cy=\"{}\" r=\"{}\" fill=\"none\" stroke=\"currentColor\" stroke-opacity=\"0.15\" "
            "stroke-width=\"{}\"/>",
            num(cx), num(cy), num(radius), num(kStrokeWidth));

        // Filled arc: how far turned, from the range's own start up to
        // the current value.
        svg += arcPath(cx, cy, radius, kMinClockDeg, valueClockDeg, "currentColor", kStrokeWidth);

        // Needle: a short radial tick near the rim at the current angle,
        // the same "a physical knob has a painted indicator line" visual
        // Gauge's own needle borrows from a speedometer.
        const Point tickOuter = pointAtClockAngle(cx, cy, radius, valueClockDeg);
        const Point tickInner = pointAtClockAngle(cx, cy, radius * 0.45, valueClockDeg);
        svg += std::format(
            "<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"currentColor\" stroke-width=\"3\" "
            "stroke-linecap=\"round\"/>",
            num(tickInner.x), num(tickInner.y), num(tickOuter.x), num(tickOuter.y));

        svg += "</svg>";
        return lumina::core::VNode(id, std::move(svg));
    }
} // widgets
// lumina
