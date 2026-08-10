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
        // Same categorical palette Chart.cpp's own defaultSeriesColor()
        // uses, duplicated rather than shared: it's seven lines of pure
        // data, and exposing it as shared API surface between the two
        // widgets would cost more (a new detail:: function neither
        // widget's public contract needs) than this small duplication
        // does. See Chart.cpp's own copy for the "why fixed literals, not
        // Theme-derived" reasoning -- identical here.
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

        // Trend colors for the latest-value readout -- fixed literals for
        // the same reason defaultSeriesColor() is: no Theme dependency.
        const lumina::style::Color kTrendUp = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c);
        const lumina::style::Color kTrendDown = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);

        std::string num(double value) {
            return std::format("{:.6g}", value);
        }

        // Reserved bottom-edge band height for the latest-value readout
        // strip -- a fixed height regardless of series count (a busy
        // multi-series chart just packs its chips tighter, see build()'s
        // own comment on that tradeoff), kept separate from the plot area
        // renderChartInner draws so the readout never overlaps real data,
        // however high a series happens to peak.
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
        // Chart::build()'s own comment on why (theme-tracking with no
        // Theme dependency here).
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
        // expects. Cheap: `windowCapacity` is meant to be a screenful of
        // points (tens, not millions), so this copy costs nothing next to
        // the SVG string-building it feeds into.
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
        // point -- SVG's own <animate>, so this is genuinely live even
        // though nothing on the client is running JS to make it so; the
        // browser's SVG engine drives the animation frame-by-frame on its
        // own once this markup lands, same as a CSS animation would.
        // Drawn on top of (not behind) the solid point circle
        // renderChartInner already drew, as a translucent ring that
        // expands past it -- a "just arrived" ping, not a replacement for
        // the point itself.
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
            // One row along the reserved bottom band, left to right --
            // "name value trend" chips packed with a fixed gap. Doesn't
            // measure text width any more precisely than the legend's own
            // ~6px/char estimate does (see Chart.cpp); a chart with many
            // series just runs its chips off the right edge rather than
            // wrapping, the same "approximate, not exact" tradeoff the
            // legend already makes.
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
                // ~6.2px/char at this font-size, same approximation basis
                // as the legend's estimate (see Chart.cpp), plus the
                // leading dot and a fixed gap before the next chip.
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
