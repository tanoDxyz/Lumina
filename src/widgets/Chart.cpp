//
// Created by syed tanveer hussain on 08/08/2026.
//

#include "lumina/widgets/Chart.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Plot-area insets inside the chart's own width/height. Left is
        // widest to leave room for y-axis value labels, bottom for the
        // x-axis category labels; top/right are just breathing room so a
        // point sitting at the maximum value isn't clipped by the edge.
        constexpr float kPadLeft = 44.0f;
        constexpr float kPadRight = 12.0f;
        constexpr float kPadTop = 12.0f;
        constexpr float kPadBottom = 28.0f;
        constexpr int kGridLines = 4;
        // Extra top inset reserved for the legend when one is drawn, so
        // it gets its own band above the plot instead of floating over
        // the top-right corner of it (where it collided with whatever
        // series happened to peak near the maximum -- the legend is drawn
        // last, so it won that overlap and hid real data).
        constexpr float kLegendBand = 20.0f;

        // Categorical palette, used per series index when a Series
        // doesn't name its own color. Deliberately fixed literals rather
        // than Theme-derived: Chart has no Theme dependency (neither does
        // any other widget -- see Table.cpp's own note on this), and a
        // categorical palette needs colors that stay distinguishable from
        // *each other*, which isn't what a Theme's semantic slots are for.
        // Wraps by modulo past the end, so an eight-series chart reuses
        // colors rather than rendering some series invisible.
        lumina::style::Color defaultSeriesColor(std::size_t index) {
            static const lumina::style::Color palette[] = {
                lumina::style::Color::rgb(0x4c, 0x8d, 0xff), // blue
                lumina::style::Color::rgb(0x5c, 0xb8, 0x5c), // green
                lumina::style::Color::rgb(0xee, 0xae, 0x5c), // amber
                lumina::style::Color::rgb(0xe0, 0x5a, 0x5a), // red
                lumina::style::Color::rgb(0xa8, 0x7a, 0xd0), // purple
                lumina::style::Color::rgb(0x4a, 0xc0, 0xc0), // teal
            };
            constexpr std::size_t count = sizeof(palette) / sizeof(palette[0]);
            return palette[index % count];
        }

        // "{:.6g}" not the default float formatting: SVG coordinates only
        // ever need a handful of significant digits, and the default would
        // emit long decimal tails that bloat every path string (which is
        // the bulk of a chart's markup, and therefore of its patch size).
        std::string num(double value) {
            return std::format("{:.6g}", value);
        }

        // Coarser than num() above on purpose: a y-axis gridline label is
        // right-anchored in a fixed ~kPadLeft-wide margin (see below), so
        // unlike a path coordinate it has a real width budget to stay
        // inside. 6 significant digits on an irregular maxValue (a live
        // chart's is rarely a round number the way a hand-picked demo
        // dataset's is) routinely produces a 7+ character string whose
        // left edge lands at a negative x -- past the SVG's own left
        // boundary, silently clipped. 4 significant digits fits the
        // margin for realistic axis ranges and is still enough precision
        // to read a gridline value by.
        std::string axisLabel(double value) {
            return std::format("{:.4g}", value);
        }

        // Highest value across every series, floored at 0. Charts here
        // always baseline at zero rather than at the data minimum -- a
        // bar chart that doesn't start at zero misrepresents its own
        // proportions, and for a line chart it keeps multiple series
        // visually comparable. Returns 1.0 for an all-zero/empty dataset
        // so the caller never divides by zero.
        double maxValueOf(const std::vector<Chart::Series>& series) {
            double maxValue = 0.0;
            for (const auto& s : series) {
                for (const double v : s.values) {
                    maxValue = std::max(maxValue, v);
                }
            }
            return maxValue > 0.0 ? maxValue : 1.0;
        }

        // Longest series length -- the effective x-axis point count, so
        // one short series doesn't truncate the whole chart's x scale.
        std::size_t pointCountOf(const std::vector<Chart::Series>& series) {
            std::size_t count = 0;
            for (const auto& s : series) {
                count = std::max(count, s.values.size());
            }
            return count;
        }
    } // namespace

    namespace detail {
        std::string renderChartInner(
            Chart::Kind kind, float widthPx, float heightPx,
            const std::vector<std::string>& labels, const std::vector<Chart::Series>& series,
            bool showAxis, bool showLegend,
            std::vector<std::pair<float, float>>* lastLinePointsOut) {
            // The legend's reserved band (see kLegendBand) only costs plot
            // height when a legend is actually drawn -- a chart with
            // showLegend=false, or no series at all, keeps the full area.
            const bool hasLegend = showLegend && !series.empty();
            const float plotTop = kPadTop + (hasLegend ? kLegendBand : 0.0f);
            const float plotW = widthPx - kPadLeft - kPadRight;
            const float plotH = heightPx - plotTop - kPadBottom;

            std::string svg;

            if (kind == Chart::Kind::Pie) {
                // Pie: only the first series is meaningful (see Series' own
                // doc comment); each value becomes one slice sized by its
                // share of the total.
                const float cx = widthPx / 2.0f;
                const float cy = heightPx / 2.0f;
                const float radius = std::min(plotW, plotH) / 2.0f;

                double total = 0.0;
                if (!series.empty()) {
                    for (const double v : series.front().values) {
                        if (v > 0.0) total += v;
                    }
                }

                if (total > 0.0) {
                    const auto& values = series.front().values;
                    double startAngle = -std::numbers::pi / 2.0; // 12 o'clock, not 3 o'clock
                    for (std::size_t i = 0; i < values.size(); ++i) {
                        if (values[i] <= 0.0) continue;
                        const double sweep = (values[i] / total) * 2.0 * std::numbers::pi;
                        const double endAngle = startAngle + sweep;
                        const double x1 = cx + radius * std::cos(startAngle);
                        const double y1 = cy + radius * std::sin(startAngle);
                        const double x2 = cx + radius * std::cos(endAngle);
                        const double y2 = cy + radius * std::sin(endAngle);
                        // SVG's arc flag: 1 for any sweep past a half circle.
                        // A single-slice (100%) pie would degenerate to a
                        // zero-length path here since start and end coincide,
                        // so it's special-cased to a plain <circle> below.
                        const int largeArc = sweep > std::numbers::pi ? 1 : 0;
                        const auto color = series.front().color
                            ? *series.front().color
                            : defaultSeriesColor(i);

                        if (values.size() == 1 || sweep >= 2.0 * std::numbers::pi - 1e-9) {
                            svg += std::format("<circle cx=\"{}\" cy=\"{}\" r=\"{}\" fill=\"{}\"/>",
                                               num(cx), num(cy), num(radius), color.toCss());
                        } else {
                            svg += std::format(
                                "<path d=\"M {} {} L {} {} A {} {} 0 {} 1 {} {} Z\" fill=\"{}\"/>",
                                num(cx), num(cy), num(x1), num(y1), num(radius), num(radius),
                                largeArc, num(x2), num(y2), color.toCss());
                        }
                        startAngle = endAngle;
                    }
                }
            } else {
                const double maxValue = maxValueOf(series);
                const std::size_t pointCount = pointCountOf(series);

                if (showAxis) {
                    for (int i = 0; i <= kGridLines; ++i) {
                        const float y = plotTop + plotH * (static_cast<float>(i) / kGridLines);
                        const double value = maxValue * (1.0 - static_cast<double>(i) / kGridLines);
                        svg += std::format(
                            "<line x1=\"{}\" y1=\"{}\" x2=\"{}\" y2=\"{}\" stroke=\"currentColor\" "
                            "stroke-opacity=\"0.15\"/>",
                            num(kPadLeft), num(y), num(kPadLeft + plotW), num(y));
                        svg += std::format(
                            "<text x=\"{}\" y=\"{}\" fill=\"currentColor\" fill-opacity=\"0.6\" "
                            "text-anchor=\"end\" dominant-baseline=\"middle\">{}</text>",
                            num(kPadLeft - 6.0f), num(y), lumina::core::escapeHtml(axisLabel(value)));
                    }
                }

                if (kind == Chart::Kind::Bar) {
                    // Bars are grouped per category: each x slot is split
                    // evenly among however many series exist, so a two-series
                    // bar chart puts its pairs side by side rather than
                    // overlapping them.
                    const float slotW = pointCount > 0 ? plotW / static_cast<float>(pointCount) : plotW;
                    const float barW = series.empty() ? slotW : (slotW * 0.7f) / static_cast<float>(series.size());
                    for (std::size_t s = 0; s < series.size(); ++s) {
                        const auto color = series[s].color ? *series[s].color : defaultSeriesColor(s);
                        for (std::size_t i = 0; i < series[s].values.size(); ++i) {
                            const double v = std::max(0.0, series[s].values[i]);
                            const float h = static_cast<float>(v / maxValue) * plotH;
                            const float x = kPadLeft + slotW * static_cast<float>(i) + slotW * 0.15f +
                                            barW * static_cast<float>(s);
                            const float y = plotTop + plotH - h;
                            svg += std::format(
                                "<rect x=\"{}\" y=\"{}\" width=\"{}\" height=\"{}\" fill=\"{}\" rx=\"2\"/>",
                                num(x), num(y), num(barW), num(h), color.toCss());
                        }
                    }
                } else {
                    // Line: one polyline per series. A single-point series
                    // still renders as a lone dot below rather than an empty
                    // (and invisible) one-vertex polyline.
                    const float stepX = pointCount > 1 ? plotW / static_cast<float>(pointCount - 1) : 0.0f;
                    for (std::size_t s = 0; s < series.size(); ++s) {
                        const auto color = series[s].color ? *series[s].color : defaultSeriesColor(s);
                        std::string points;
                        float lastX = 0.0f, lastY = 0.0f;
                        bool hasPoint = false;
                        for (std::size_t i = 0; i < series[s].values.size(); ++i) {
                            const double v = std::max(0.0, series[s].values[i]);
                            const float x = kPadLeft + stepX * static_cast<float>(i);
                            const float y = plotTop + plotH - static_cast<float>(v / maxValue) * plotH;
                            if (!points.empty()) points += " ";
                            points += num(x) + "," + num(y);
                            svg += std::format("<circle cx=\"{}\" cy=\"{}\" r=\"3\" fill=\"{}\"/>",
                                               num(x), num(y), color.toCss());
                            lastX = x;
                            lastY = y;
                            hasPoint = true;
                        }
                        if (series[s].values.size() > 1) {
                            svg += std::format(
                                "<polyline points=\"{}\" fill=\"none\" stroke=\"{}\" stroke-width=\"2\" "
                                "stroke-linejoin=\"round\" stroke-linecap=\"round\"/>",
                                points, color.toCss());
                        }
                        if (lastLinePointsOut && hasPoint) {
                            lastLinePointsOut->emplace_back(lastX, lastY);
                        }
                    }
                }

                // X-axis category labels -- skipped entirely past the end of
                // `labels` (a series longer than its labels renders unlabeled,
                // see Chart::setLabels()' own doc comment).
                //
                // Thinned to every Nth label once they'd otherwise overlap:
                // at ~40px of horizontal room per label (enough for a short
                // category name at this font size), a chart with more points
                // than it has width for renders every 2nd, 3rd, ... label
                // instead of printing all of them into an unreadable smear.
                // Plain integer stride rather than measuring each string --
                // real text widths aren't available server-side (same
                // constraint the legend's own ~6px/char estimate notes), and
                // a uniform stride keeps the surviving labels evenly spaced,
                // which reads better than a ragged best-fit selection anyway.
                const float slotW = pointCount > 0 ? plotW / static_cast<float>(pointCount) : plotW;
                const float stepX = pointCount > 1 ? plotW / static_cast<float>(pointCount - 1) : 0.0f;
                constexpr float kMinLabelSpacing = 40.0f;
                const std::size_t labelStride = [&] {
                    if (pointCount == 0) return std::size_t{1};
                    const float perLabel = plotW / static_cast<float>(pointCount);
                    if (perLabel >= kMinLabelSpacing) return std::size_t{1};
                    return static_cast<std::size_t>(std::ceil(kMinLabelSpacing / std::max(perLabel, 0.001f)));
                }();
                for (std::size_t i = 0; i < labels.size() && i < pointCount; i += labelStride) {
                    const float x = kind == Chart::Kind::Bar
                        ? kPadLeft + slotW * static_cast<float>(i) + slotW / 2.0f
                        : kPadLeft + stepX * static_cast<float>(i);
                    svg += std::format(
                        "<text x=\"{}\" y=\"{}\" fill=\"currentColor\" fill-opacity=\"0.6\" "
                        "text-anchor=\"middle\">{}</text>",
                        num(x), num(heightPx - 10.0f), lumina::core::escapeHtml(labels[i]));
                }
            }

            if (hasLegend) {
                // Legend sits in its own reserved band above the plot (see
                // kLegendBand / plotTop), laid out right to left so it never
                // collides with the y-axis labels on the left regardless of
                // how many series there are.
                const float legendCenterY = kPadTop + kLegendBand / 2.0f;
                float legendX = widthPx - kPadRight;
                for (std::size_t s = series.size(); s-- > 0;) {
                    const auto color = series[s].color ? *series[s].color : defaultSeriesColor(s);
                    const std::string& name = series[s].name;
                    // ~6px per character is a deliberate approximation --
                    // measuring real text width would need font metrics this
                    // has no access to server-side; slight over/under-estimate
                    // only shifts the legend's own spacing, nothing else.
                    //
                    // The 29 below is rect width (9) + rect-to-text gap (4)
                    // + a 16px gap to the *next* (more rightward) entry --
                    // deliberately generous rather than the bare minimum:
                    // with only a ~5px nominal gap, any real text rendering
                    // wider than the 6px/char estimate above (routine for a
                    // string like "CPU %", whose uppercase letters and "%"
                    // run wider than average) eats that gap entirely and
                    // the next entry's square lands flush against this
                    // entry's text with no visible separation at all.
                    const float textW = static_cast<float>(name.size()) * 6.0f;
                    legendX -= textW + 29.0f;
                    svg += std::format(
                        "<rect x=\"{}\" y=\"{}\" width=\"9\" height=\"9\" fill=\"{}\" rx=\"2\"/>",
                        num(legendX), num(legendCenterY - 4.5f), color.toCss());
                    svg += std::format(
                        "<text x=\"{}\" y=\"{}\" fill=\"currentColor\" fill-opacity=\"0.75\" "
                        "dominant-baseline=\"middle\">{}</text>",
                        num(legendX + 13.0f), num(legendCenterY), lumina::core::escapeHtml(name));
                }
            }

            return svg;
        }
    } // namespace detail

    Chart::Chart(std::string id, Kind kind, float widthPx, float heightPx)
        : id(std::move(id)), kind(kind), widthPx(widthPx), heightPx(heightPx) {}

    Chart::~Chart() {
        lumina::core::registerWithCurrentParent(build());
    }

    Chart& Chart::setLabels(std::vector<std::string> newLabels) {
        labels = std::move(newLabels);
        return *this;
    }

    Chart& Chart::addSeries(Series newSeries) {
        series.push_back(std::move(newSeries));
        return *this;
    }

    lumina::core::VNode Chart::build() const {
        // "currentColor" throughout for axes/labels/legend text, never a
        // fixed ink color: an SVG inherits the surrounding text color, so
        // the chart's own chrome automatically tracks whatever theme it's
        // rendered inside (an app's inline color, or www/index.html's
        // --lumina-text default) with no Theme dependency here -- the same
        // reasoning Table.cpp's own borders use.
        std::string svg = std::format(
            "<svg id=\"{}\" class=\"lumina-chart\" width=\"{}\" height=\"{}\" viewBox=\"0 0 {} {}\" "
            "xmlns=\"http://www.w3.org/2000/svg\" font-size=\"11\" font-family=\"inherit\"",
            id, num(widthPx), num(heightPx), num(widthPx), num(heightPx));
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            svg += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        svg += customAttributes.toHtml() + ">";

        svg += detail::renderChartInner(kind, widthPx, heightPx, labels, series, showAxis, showLegend);

        svg += "</svg>";

        lumina::core::VNode node(id, std::move(svg));
        node.setOwnAttributes(customAttributes.getEntries());
        return node;
    }
} // widgets
// lumina
