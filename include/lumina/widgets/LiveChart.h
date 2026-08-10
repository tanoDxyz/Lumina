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
    // as Chart (see Chart.h's own doc comment for why SVG-from-C++ rather
    // than a client charting library -- everything said there applies
    // here too, including its stated tradeoff of no built-in
    // hover/zoom/pan interactivity), specialized for data that arrives
    // continuously rather than as one static dataset handed over once.
    //
    // Where Chart holds whatever `series` a caller last set via
    // setLabels()/addSeries(), LiveChart holds a fixed-capacity window:
    // push() appends one new x-slot and evicts the oldest point once the
    // window is full, so the chart always shows exactly its most recent
    // `capacity` points -- a live tail, not a growing history a caller
    // has to trim by hand. Feeding it is expected to look like:
    //
    //   LiveChart cpu("cpu-chart", LiveChart::Kind::Line, /*capacity=*/60);
    //   cpu.addSeries({.name = "cpu %"});
    //   // ...from a timer tick, via Server::defer() (see its own doc
    //   // comment for the threading contract this relies on):
    //   cpu.push(nowLabel, currentCpuPercent);
    //
    // Rendering itself is not reimplemented: build() calls the same
    // lumina::widgets::detail::renderChartInner() Chart::build() does
    // (see Chart.h), so a LiveChart and a same-sized Chart drawing the
    // same window of data produce identical plot markup -- gridlines,
    // bars/line, axis labels, legend, all of it. What LiveChart adds on
    // top is purely the "this is live" chrome: a pulsing ring on each
    // series' newest point (SVG's own <animate>, no client JS, same
    // "just markup" stance as the rest of this widget catalog -- see
    // Chart.h) and an optional latest-value-plus-trend readout strip.
    class LiveChart {
        public:
            enum class Kind { Line, Bar };

            struct SeriesSpec {
                std::string name;
                // Unset picks a color from the same built-in palette
                // Chart::Series uses, by registration order -- see
                // Chart.cpp's defaultSeriesColor().
                std::optional<lumina::style::Color> color;
            };

            // `capacity` is the rolling window size -- push() past
            // capacity silently evicts the oldest point rather than
            // growing forever or erroring, the same "a normal state to
            // be in, not an error" stance Chart's own out-of-range
            // handling takes. Clamped to at least 1 so there's always
            // room for the newest point.
            LiveChart(std::string id, Kind kind, std::size_t capacity,
                      float widthPx = 480.0f, float heightPx = 260.0f);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~LiveChart();

            // Registers a series; its window starts empty and fills in
            // as push() is called. Registration order is what every
            // push()'s `values` are matched against -- add every series
            // before the first push(), not partway through streaming
            // (a series added mid-stream starts one push "behind" the
            // others, same as it would for Chart::addSeries() called
            // between two setLabels() calls of different lengths).
            LiveChart& addSeries(SeriesSpec spec);

            // Appends one x-slot: `label` plus one value per registered
            // series (in registration order). Fewer values than series
            // pads the missing ones with 0.0; extra values past the
            // series count are ignored -- both are "a normal state to be
            // in", not an error. Evicts the oldest point once the window
            // would otherwise exceed `capacity`.
            LiveChart& push(std::string label, std::vector<double> values);

            // Convenience for the common single-series case.
            LiveChart& push(std::string label, double value);

            // See Chart::setShowAxis()/setShowLegend() -- identical
            // meaning here, applied to whatever's currently in the
            // rolling window.
            LiveChart& setShowAxis(bool show) { showAxis = show; return *this; }
            LiveChart& setShowLegend(bool show) { showLegend = show; return *this; }

            // Draws each series' current value -- and, once at least two
            // points exist, a colored up/down/flat trend arrow against
            // the previous value -- in a reserved strip along the
            // chart's bottom edge. On by default. Reserves its own
            // vertical band distinct from the plot area (rather than
            // overlaying it), so it never collides with a peak sitting
            // near the top of the chart or with the legend.
            LiveChart& setShowLatestValues(bool show) { showLatestValues = show; return *this; }

            // Pulses a ring on each series' newest point via SVG
            // <animate> -- purely decorative motion, so it's the first
            // thing to disable on a chart embedded somewhere that motion
            // would be distracting. On by default; ignored for Kind::Bar
            // (see renderChartInner's own note on why a pulse is only a
            // well-defined thing for a Line's newest sample, not a bar).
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
            // Deliberately NOT keyed per-element internally, same as
            // Chart::build() -- see its own doc comment for why a whole-
            // chart replace is the right granularity here too. A live
            // chart re-sends its full (still just a few KB) SVG on every
            // push(), which is the point: the wire cost of "the window
            // slid by one point" and "the whole dataset changed" are the
            // same, so there's no incentive to special-case the former.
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
