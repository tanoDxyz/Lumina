//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Gauge.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Same "{:.6g}" reasoning as Chart.cpp's own num() -- SVG
        // coordinates only ever need a handful of significant digits.
        std::string num(double value) {
            return std::format("{:.6g}", value);
        }

        struct Point {
            float x;
            float y;
        };

        // `angle` in radians, 0 = rightmost point, increasing
        // counterclockwise (standard math convention) -- the `- r*sin`
        // (not `+`) is what turns that into "bulges upward" in SVG's
        // y-down coordinate system: angle=pi/2 (theoretically "up" in
        // math convention) lands at cy-r, above the baseline, which is
        // what a gauge's arc is supposed to do.
        Point pointOnArc(float cx, float cy, float r, double angle) {
            return {cx + static_cast<float>(r * std::cos(angle)), cy - static_cast<float>(r * std::sin(angle))};
        }

        // Angle for a fraction f in [0, 1] along the gauge, left-to-right
        // through the top: f=0 -> pi (leftmost/minValue), f=0.5 -> pi/2
        // (topmost/midpoint), f=1 -> 0 (rightmost/maxValue).
        double angleForFraction(double f) {
            return std::numbers::pi * (1.0 - std::clamp(f, 0.0, 1.0));
        }

        // One stroked arc segment from `fromAngle` to `toAngle`
        // (fromAngle > toAngle -- i.e. left-to-right/clockwise, see
        // pointOnArc's own doc comment). Nudges a sweep at or past 180
        // degrees by a visually-imperceptible epsilon first -- SVG's arc
        // command is ambiguous/degenerate at exactly 180 degrees (the
        // same problem Chart.cpp's own pie chart hits at exactly 360,
        // solved there with a circle fallback; here a tiny nudge is
        // simpler and keeps every sweep on the same single-arc-command
        // path rather than needing a second segment to split an exact
        // semicircle in two), which is also what makes the large-arc
        // flag always 0 below -- a sweep kept strictly under 180 never
        // needs it.
        std::string arcSegment(float cx, float cy, float r, double fromAngle, double toAngle,
                                const std::string& color, float strokeWidth, float opacity = 1.0f) {
            if (fromAngle - toAngle >= std::numbers::pi - 1e-3) {
                toAngle = fromAngle - (std::numbers::pi - 1e-3);
            }
            const Point start = pointOnArc(cx, cy, r, fromAngle);
            const Point end = pointOnArc(cx, cy, r, toAngle);
            return std::format(
                "<path d=\"M {} {} A {} {} 0 0 1 {} {}\" fill=\"none\" stroke=\"{}\" stroke-width=\"{}\" "
                "stroke-opacity=\"{}\" stroke-linecap=\"round\"/>",
                num(start.x), num(start.y), num(r), num(r), num(end.x), num(end.y), color, num(strokeWidth),
                num(opacity));
        }
    } // namespace

    Gauge::Gauge(std::string id, double value, double min, double max, float widthPx, float heightPx)
        : id(std::move(id)), value(value), minValue(min), maxValue(max), widthPx(widthPx), heightPx(heightPx) {}

    Gauge::~Gauge() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Gauge::build() const {
        // kValuePad reserves a band below the semicircle's flat baseline
        // for the numeric readout, so the label never overlaps the arc
        // itself regardless of how large the needle/zones get.
        constexpr float kValuePad = 34.0f;
        constexpr float kSidePad = 12.0f;
        constexpr float kTopPad = 10.0f;
        constexpr float kStrokeWidth = 14.0f;

        const float cx = widthPx / 2.0f;
        const float baselineY = heightPx - kValuePad;
        const float radius = std::min(widthPx / 2.0f - kSidePad, baselineY - kTopPad);

        // Floored the same way Chart.cpp's own maxValueOf() avoids a
        // divide-by-zero for a degenerate all-equal range.
        const double range = maxValue > minValue ? maxValue - minValue : 1.0;
        const double fraction = std::clamp((value - minValue) / range, 0.0, 1.0);

        std::string svg = std::format(
            "<svg id=\"{}\" class=\"lumina-gauge\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\" "
            "xmlns=\"http://www.w3.org/2000/svg\" font-size=\"11\" font-family=\"inherit\"",
            id, num(widthPx), num(heightPx), num(widthPx), num(heightPx));
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            svg += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        svg += customAttributes.toHtml() + ">";

        // Track: the caller's threshold zones, each its own colored
        // segment, or (no zones set) one plain neutral arc -- same
        // "faint neutral chrome" convention Chart's own gridlines use
        // (stroke-opacity 0.15 on currentColor).
        if (zones.empty()) {
            svg += arcSegment(cx, baselineY, radius, angleForFraction(0.0), angleForFraction(1.0), "currentColor",
                              kStrokeWidth, 0.15f);
        } else {
            double previousUpTo = minValue;
            for (const auto& zone : zones) {
                const double zoneStart = std::clamp(previousUpTo, minValue, maxValue);
                const double zoneEnd = std::clamp(zone.upTo, minValue, maxValue);
                if (zoneEnd > zoneStart) {
                    const double fStart = (zoneStart - minValue) / range;
                    const double fEnd = (zoneEnd - minValue) / range;
                    svg += arcSegment(cx, baselineY, radius, angleForFraction(fStart), angleForFraction(fEnd),
                                      zone.color.toCss(), kStrokeWidth);
                }
                previousUpTo = zone.upTo;
            }
            // Leftover range past the last zone, if any -- neutral, same
            // "not an error" stance as Zone's own doc comment.
            if (previousUpTo < maxValue) {
                const double fStart = std::clamp((previousUpTo - minValue) / range, 0.0, 1.0);
                svg += arcSegment(cx, baselineY, radius, angleForFraction(fStart), angleForFraction(1.0),
                                  "currentColor", kStrokeWidth, 0.15f);
            }
        }

        // Needle: a plain line from center to just inside the track,
        // plus a small hub circle -- kept short of the track's own inner
        // edge (radius - half the stroke width) so its tip never pokes
        // out past the arc it's pointing at.
        const double needleAngle = angleForFraction(fraction);
        const float needleLength = radius - kStrokeWidth * 0.5f - 4.0f;
        const Point needleTip = pointOnArc(cx, baselineY, needleLength, needleAngle);
        const std::string needleColor = visualStyle.textColor ? visualStyle.textColor->toCss() : "currentColor";
        svg += std::format(
            "<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"{}\" stroke-width=\"3\" "
            "stroke-linecap=\"round\"/>",
            num(cx), num(baselineY), num(needleTip.x), num(needleTip.y), needleColor);
        svg += std::format("<circle cx=\"{}\" cy=\"{}\" r=\"5\" fill=\"{}\"/>", num(cx), num(baselineY),
                           needleColor);

        // Value readout, centered below the baseline.
        const std::string valueText = num(value) + unit;
        svg += std::format(
            "<text x=\"{}\" y=\"{}\" fill=\"currentColor\" text-anchor=\"middle\" font-size=\"18\" "
            "font-weight=\"600\" dominant-baseline=\"middle\">{}</text>",
            num(cx), num(baselineY + 20.0f), lumina::core::escapeHtml(valueText));

        svg += "</svg>";
        return lumina::core::VNode(id, std::move(svg));
    }
} // widgets
// lumina
