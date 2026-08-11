//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_LIVECHART_H
#define PROJECT_LIVECHART_H
#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A rolling-window streaming chart. Same server-rendered-SVG approach
    // as Chart (see Chart.h), for data that arrives continuously instead
    // of as one static dataset.
    //
    // Holds a fixed-capacity window: push() appends one x-slot and evicts
    // the oldest point once full, so the chart always shows the most
    // recent `capacity` points -- a live tail, not a history to trim by
    // hand.
    //
    //   LiveChart cpu("cpu-chart", LiveChart::Kind::Line, /*capacity=*/60);
    //   cpu.addSeries({.name = "cpu %"});
    //   // from a timer tick, via Server::defer():
    //   cpu.push(nowLabel, currentCpuPercent);
    //
    // build() reuses Chart's own renderChartInner() (see Chart.h), so a
    // LiveChart and a same-sized Chart drawing the same data produce
    // identical plot markup. LiveChart adds only the "live" chrome on
    // top: a pulsing ring on each series' newest point (SVG <animate>,
    // no client JS) and an optional latest-value/trend readout strip.
    class LiveChart {
        public:
            enum class Kind { Line, Bar };

            struct SeriesSpec {
                std::string name;
                // Unset picks a color from the built-in palette, by
                // registration order (see Chart.cpp's defaultSeriesColor()).
                std::optional<lumina::style::Color> color;
            };

            // `capacity` is the rolling window size; push() past capacity
            // evicts the oldest point rather than growing or erroring.
            // Clamped to at least 1.
            LiveChart(std::string id, Kind kind, std::size_t capacity,
                      float widthPx = 480.0f, float heightPx = 260.0f);

            // See Chart::~Chart() -- same builder-DSL auto-attach mechanism.
            ~LiveChart();

            // Registers a series; its window starts empty and fills as
            // push() is called. Registration order matches push()'s
            // `values` order -- add all series before the first push(),
            // since one added mid-stream starts one push behind the
            // others.
            LiveChart& addSeries(SeriesSpec spec);

            // Appends one x-slot: `label` plus one value per registered
            // series (in registration order). Missing values are padded
            // with 0.0; extra values are ignored. Evicts the oldest point
            // once past `capacity`.
            LiveChart& push(std::string label, std::vector<double> values);

            // Convenience for the common single-series case.
            LiveChart& push(std::string label, double value);

            // Same meaning as Chart::setShowAxis()/setShowLegend(),
            // applied to the current rolling window.
            LiveChart& setShowAxis(bool show) { showAxis = show; return *this; }
            LiveChart& setShowLegend(bool show) { showLegend = show; return *this; }

            // Draws each series' latest value, plus a colored up/down/flat
            // trend arrow once at least two points exist, in a reserved
            // strip along the bottom edge. On by default. Uses its own
            // band separate from the plot area, so it never overlaps a
            // peak or the legend.
            LiveChart& setShowLatestValues(bool show) { showLatestValues = show; return *this; }

            // Pulses a ring on each series' newest point via SVG
            // <animate> -- purely decorative, so disable it where motion
            // would be distracting. On by default; ignored for Kind::Bar.
            LiveChart& setPulseLatest(bool pulse) { pulseLatest = pulse; return *this; }

            std::size_t capacity() const { return windowCapacity; }
            std::size_t size() const { return labels.size(); }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces this chart's <svg> markup for its current window.
            //
            // Not keyed per-element, same as Chart::build() -- a whole-
            // chart replace is the right granularity. A live chart
            // re-sends its full SVG (still just a few KB) on every
            // push(); the wire cost of one point sliding vs. the whole
            // dataset changing is the same either way.
            lumina::core::VNode build() const;

        private:
            struct Series {
                std::string name;
                std::deque<double> values;
                std::optional<lumina::style::Color> color;
            };

            std::string id;
            Kind kind;
            std::size_t windowCapacity;
            float widthPx;
            float heightPx;
            std::deque<std::string> labels;
            std::vector<Series> series;
            bool showAxis = true;
            bool showLegend = true;
            bool showLatestValues = true;
            bool pulseLatest = true;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_LIVECHART_H
