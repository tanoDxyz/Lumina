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

        // `clockDeg`: 0 = 12 o'clock (top), positive = clockwise -- how a
        // person thinks about a knob's position, not how SVG/math angles
        // are conventionally measured. Converts to standard math radians
        // internally, then flips the y term (like Gauge.cpp's
        // pointOnArc) since SVG's y grows downward.
        Point pointAtClockAngle(double cx, double cy, double r, double clockDeg) {
            const double mathRad = (90.0 - clockDeg) * std::numbers::pi / 180.0;
            return {cx + r * std::cos(mathRad), cy - r * std::sin(mathRad)};
        }

        // One stroked arc, always sweeping clockwise (toClockDeg >=
        // fromClockDeg). Unlike Gauge's arcSegment, a knob's sweep can
        // exceed 180 degrees, so this computes a real large-arc-flag
        // instead of Gauge's under-180 shortcut.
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
        // atan2 in math convention -- see pointAtClockAngle for why it's
        // `-(y - cy)`, not `y - cy`.
        const double mathRad = std::atan2(-(y - cy), x - cx);
        double clockDeg = 90.0 - mathRad * 180.0 / std::numbers::pi;
        // Normalize into (-180, 180] -- the 90-degree rotation above can
        // push the angle just outside atan2's own range.
        while (clockDeg > 180.0) clockDeg -= 360.0;
        while (clockDeg <= -180.0) clockDeg += 360.0;
        // Dead zone past +-135 clamps to the nearer end (see class
        // comment) rather than wrapping.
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
        // page underneath it -- without it, the browser may hand the
        // gesture to scrolling instead of pointermove.
        std::string css = "touch-action:none;cursor:grab;" + lumina::style::toCss(visualStyle);
        svg += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        svg += customAttributes.toHtml() + ">";

        // Invisible hit area, drawn first so it sits under everything
        // else. Filled `transparent`, not `none`: the other shapes here
        // use `fill="none"`, which under SVG's default pointer-events
        // makes only their stroked outlines clickable -- without this,
        // the knob's face wouldn't respond to a pointerdown except
        // directly on a thin stroke line. Slightly larger than the
        // visible track for a more forgiving touch target.
        svg += std::format(
            "<circle cx=\"{}\" cy=\"{}\" r=\"{}\" fill=\"transparent\"/>", num(cx), num(cy),
            num(std::min(widthPx, heightPx) / 2.0));

        // Track: a faint full circle -- reads as round even though only
        // 270 degrees are actually draggable; the bottom 90 is a dead
        // zone, not a gap.
        svg += std::format(
            "<circle cx=\"{}\" cy=\"{}\" r=\"{}\" fill=\"none\" stroke=\"currentColor\" stroke-opacity=\"0.15\" "
            "stroke-width=\"{}\"/>",
            num(cx), num(cy), num(radius), num(kStrokeWidth));

        // Filled arc: how far turned, from the range's own start up to
        // the current value.
        svg += arcPath(cx, cy, radius, kMinClockDeg, valueClockDeg, "currentColor", kStrokeWidth);

        // Needle: a short tick near the rim at the current angle, like a
        // physical knob's indicator line.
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
