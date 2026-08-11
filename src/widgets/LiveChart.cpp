//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/LiveChart.h"

#include "lumina/core/Builder.h"
#include "lumina/widgets/Chart.h"

#include <algorithm>
#include <format>

namespace lumina::widgets {
    namespace {
        // Same categorical palette as Chart.cpp's defaultSeriesColor(),
        // duplicated rather than shared -- not worth a new detail::
        // function for seven lines of data. See Chart.cpp for the
        // fixed-literals-not-Theme reasoning.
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

        // Trend colors for the latest-value readout -- fixed literals, no
        // Theme dependency, same as defaultSeriesColor().
        const lumina::style::Color kTrendUp = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c);
        const lumina::style::Color kTrendDown = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);

        std::string num(double value) {
            return std::format("{:.6g}", value);
        }

        // Reserved bottom-edge band height for the latest-value readout
        // strip -- fixed regardless of series count (a busy chart just
        // packs chips tighter), kept separate from the plot area so the
        // readout never overlaps data.
        constexpr float kReadoutBandHeight = 22.0f;
        constexpr float kPulseMaxRadius = 8.0f;
    } // namespace

    LiveChart::LiveChart(std::string id, Kind kind, std::size_t capacity, float widthPx, float heightPx)
        : id(std::move(id)), kind(kind), windowCapacity(std::max<std::size_t>(1, capacity)),
          widthPx(widthPx), heightPx(heightPx) {}

    LiveChart::~LiveChart() {
        lumina::core::registerWithCurrentParent(build());
    }

    LiveChart& LiveChart::addSeries(SeriesSpec spec) {
        series.push_back(Series{.name = std::move(spec.name), .values = {}, .color = spec.color});
        return *this;
    }

    LiveChart& LiveChart::push(std::string label, std::vector<double> values) {
        labels.push_back(std::move(label));
        for (std::size_t s = 0; s < series.size(); ++s) {
            series[s].values.push_back(s < values.size() ? values[s] : 0.0);
        }

        if (labels.size() > windowCapacity) {
            labels.pop_front();
            for (auto& s : series) {
                if (!s.values.empty()) s.values.pop_front();
            }
        }
        return *this;
    }

    LiveChart& LiveChart::push(std::string label, double value) {
        return push(std::move(label), std::vector<double>{value});
    }

    lumina::core::VNode LiveChart::build() const {
        const float plotHeight = heightPx - (showLatestValues ? kReadoutBandHeight : 0.0f);

        // "currentColor" throughout for axes/labels/legend text -- see
        // Chart::build() for why (theme tracking without a Theme
        // dependency).
        std::string svg = std::format(
            "<svg id=\"{}\" class=\"lumina-chart lumina-live-chart\" width=\"{}\" height=\"{}\" "
            "viewBox=\"0 0 {} {}\" xmlns=\"http://www.w3.org/2000/svg\" font-size=\"11\" "
            "font-family=\"inherit\"",
            id, num(widthPx), num(heightPx), num(widthPx), num(heightPx));
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            svg += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        svg += customAttributes.toHtml() + ">";

        // Snapshot the rolling deques into the vectors renderChartInner
        // expects. Cheap -- `windowCapacity` is meant to be a screenful
        // of points (tens, not millions).
        std::vector<std::string> labelSnapshot(labels.begin(), labels.end());
        std::vector<Chart::Series> seriesSnapshot;
        seriesSnapshot.reserve(series.size());
        for (const auto& s : series) {
            seriesSnapshot.push_back(Chart::Series{
                .name = s.name,
                .values = std::vector<double>(s.values.begin(), s.values.end()),
                .color = s.color,
            });
        }

        const Chart::Kind innerKind = kind == Kind::Bar ? Chart::Kind::Bar : Chart::Kind::Line;
        std::vector<std::pair<float, float>> lastPoints;
        svg += detail::renderChartInner(innerKind, widthPx, plotHeight, labelSnapshot, seriesSnapshot,
                                         showAxis, showLegend,
                                         pulseLatest && innerKind == Chart::Kind::Line ? &lastPoints : nullptr);

        // Live pulse: an expanding, fading ring on each series' newest
        // point, via SVG <animate> -- the browser drives the animation
        // itself once the markup lands, no client JS needed. Drawn on
        // top of the solid point circle renderChartInner already drew,
        // as a translucent ring expanding past it.
        for (std::size_t i = 0; i < lastPoints.size(); ++i) {
            const auto [x, y] = lastPoints[i];
            const auto color = seriesSnapshot[i].color ? *seriesSnapshot[i].color : defaultSeriesColor(i);
            svg += std::format(
                "<circle cx=\"{}\" cy=\"{}\" r=\"3\" fill=\"none\" stroke=\"{}\" stroke-width=\"2\">"
                "<animate attributeName=\"r\" values=\"3;{}\" dur=\"1.6s\" repeatCount=\"indefinite\"/>"
                "<animate attributeName=\"opacity\" values=\"0.7;0\" dur=\"1.6s\" repeatCount=\"indefinite\"/>"
                "</circle>",
                num(x), num(y), color.toCss(), num(kPulseMaxRadius));
        }

        if (showLatestValues) {
            // One row along the reserved bottom band: "name value trend"
            // chips packed with a fixed gap, left to right. Text width is
            // an estimate (~6px/char, same basis as the legend in
            // Chart.cpp); a chart with many series runs chips off the
            // right edge rather than wrapping.
            const float rowY = plotHeight + kReadoutBandHeight / 2.0f + 4.0f;
            float x = 8.0f;
            for (std::size_t i = 0; i < series.size(); ++i) {
                const auto color = series[i].color ? *series[i].color : defaultSeriesColor(i);
                const auto& values = series[i].values;
                const double latest = values.empty() ? 0.0 : values.back();

                std::string trendGlyph = "–"; // – flat, or no history yet
                lumina::style::Color trendColor = color;
                if (values.size() >= 2) {
                    const double previous = values[values.size() - 2];
                    if (latest > previous) {
                        trendGlyph = "▲"; // ▲
                        trendColor = kTrendUp;
                    } else if (latest < previous) {
                        trendGlyph = "▼"; // ▼
                        trendColor = kTrendDown;
                    }
                }

                const std::string label = std::format("{}: {} {}", series[i].name, num(latest), trendGlyph);
                svg += std::format(
                    "<circle cx=\"{}\" cy=\"{}\" r=\"3.5\" fill=\"{}\"/>",
                    num(x), num(rowY - 3.5f), color.toCss());
                svg += std::format(
                    "<text x=\"{}\" y=\"{}\" fill=\"{}\" dominant-baseline=\"middle\">{}</text>",
                    num(x + 8.0f), num(rowY), trendColor.toCss(), lumina::core::escapeHtml(label));
                // ~6.2px/char estimate (same basis as the legend in
                // Chart.cpp), plus the leading dot and a fixed gap before
                // the next chip.
                x += 14.0f + static_cast<float>(label.size()) * 6.2f + 16.0f;
            }
        }

        svg += "</svg>";

        lumina::core::VNode node(id, std::move(svg));
        node.setOwnAttributes(customAttributes.getEntries());
        return node;
    }
} // widgets
// lumina
