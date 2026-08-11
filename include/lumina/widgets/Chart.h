//
// Created by syed tanveer hussain on 08/08/2026.
//

#ifndef PROJECT_CHART_H
#define PROJECT_CHART_H
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // Line/Bar/Pie charts, rendered as plain SVG generated server-side in
    // C++ -- no client-side charting library, no <canvas>, no new client JS.
    //
    // @par Why SVG-from-C++ rather than Chart.js/ECharts
    // Every other widget here is server-rendered markup the client only
    // patches. A real charting library would invert that: the server
    // ships data, and client JS owns what's on screen -- a second
    // rendering model alongside the diff/patch pipeline. SVG avoids this:
    // a chart is markup like anything else, so it diffs, patches, and
    // themes like a Table or ListView, and keeps www/index.html
    // dependency-free.
    //
    // The tradeoff: no built-in interactivity (hover tooltips, zoom, pan,
    // animated transitions) -- that's what a real charting library buys
    // you. This widget covers the "display this data" case; a caller
    // needing more can reach for Style::rawCss/Attributes as usual.
    class Chart {
        public:
            enum class Kind { Line, Bar, Pie };

            // One named, colored series. For Line/Bar every series shares
            // the chart's `labels` as its x-axis; for Pie only the first
            // series is used (a pie of pies isn't a thing) and each of its
            // values becomes one slice.
            struct Series {
                std::string name;
                std::vector<double> values;
                // Unset picks a color from a built-in palette by series
                // index -- see Chart.cpp's defaultSeriesColor(). Set it to
                // pull from a Theme instead, like any other widget's colors.
                std::optional<lumina::style::Color> color;
            };

            Chart(std::string id, Kind kind, float widthPx = 480.0f, float heightPx = 260.0f);

            // Auto-attaches to the enclosing builder scope, same as
            // Button::~Button().
            ~Chart();

            // X-axis category labels (Line/Bar) or slice labels (Pie).
            // A series longer than `labels` renders its extra points
            // unlabeled rather than erroring.
            Chart& setLabels(std::vector<std::string> newLabels);
            Chart& addSeries(Series series);

            // Draw the y-axis gridlines/value labels (Line/Bar only --
            // meaningless for Pie, ignored there). On by default.
            Chart& setShowAxis(bool show) { showAxis = show; return *this; }

            // Draw the series-name legend. On by default; a single-series
            // chart often reads better without one.
            Chart& setShowLegend(bool show) { showLegend = show; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces this chart's <svg> markup for its current data.
            //
            // Not keyed per-element: the whole chart is one leaf VNode, so
            // a data change re-sends the full markup as one SetOutputOp
            // rather than per-bar/per-point patches. A whole new dataset
            // is the normal case anyway, which is a full replace either way.
            lumina::core::VNode build() const;

        private:
            std::string id;
            Kind kind;
            float widthPx;
            float heightPx;
            std::vector<std::string> labels;
            std::vector<Series> series;
            bool showAxis = true;
            bool showLegend = true;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };

    // Implementation detail shared with LiveChart -- not part of the
    // public widget API.
    namespace detail {
        // Draws everything inside a chart's plot area -- gridlines, bars,
        // line/points, pie slices, axis labels, legend -- as inner SVG
        // markup with no outer <svg> wrapper (the caller owns that, since
        // id/dimensions/Style/Attributes differ per widget). Shared so
        // Chart and LiveChart don't duplicate this drawing logic.
        //
        // @param lastLinePointsOut When non-null and `kind` is Line,
        //        filled with the final on-screen (x, y) pixel coordinate
        //        of each series' most recent point, in series order --
        //        what LiveChart needs to draw a "new data arrived" pulse
        //        without recomputing padding/scale math itself. Left
        //        untouched for Bar/Pie.
        std::string renderChartInner(
            Chart::Kind kind, float widthPx, float heightPx,
            const std::vector<std::string>& labels, const std::vector<Chart::Series>& series,
            bool showAxis, bool showLegend,
            std::vector<std::pair<float, float>>* lastLinePointsOut = nullptr);
    } // namespace detail
} // widgets
// lumina

#endif //PROJECT_CHART_H
