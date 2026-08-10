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
    // Line/Bar/Pie charts, rendered as plain SVG generated *server-side*
    // in C++ -- no client-side charting library, no <canvas>, no new
    // client JS of any kind.
    //
    // @par Why SVG-from-C++ rather than Chart.js/ECharts
    // Every other widget in this catalog is server-rendered markup that
    // the client only ever patches (see the repo README's "no client-side
    // virtual DOM" note and Server.hpp's own doc comment). A real
    // charting library would invert that for this one widget: the server
    // would ship *data* instead of markup, and a pile of client JS would
    // own what's actually on screen -- a second, parallel rendering model
    // living alongside the diff/patch pipeline, with its own update path
    // that diffTrees() knows nothing about. SVG sidesteps all of it: a
    // chart is just markup like everything else, so it diffs, patches,
    // and themes exactly like a Table or a ListView does, and a data
    // change re-renders through the pipeline that already exists rather
    // than around it. It also keeps www/index.html dependency-free (no
    // bundled library, no CDN, nothing to keep versioned).
    //
    // The tradeoff, stated plainly: no built-in interactivity (hover
    // tooltips, click-to-zoom, drag-to-pan, animated transitions) -- those
    // are what a real charting library buys you, and they'd need either
    // client JS or a server round trip per mouse move. This widget
    // deliberately covers the "display this data" case, which is the
    // overwhelming majority of dashboard charting, and leaves the
    // interactive case to a caller who genuinely needs it (Style::rawCss
    // and Attributes remain the escape hatches, same as everywhere else).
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
                // pull from a Theme (theme.primary, theme.success, ...)
                // like any other widget's colors.
                std::optional<lumina::style::Color> color;
            };

            Chart(std::string id, Kind kind, float widthPx = 480.0f, float heightPx = 260.0f);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Chart();

            // X-axis category labels (Line/Bar) or slice labels (Pie).
            // A series longer than `labels` simply renders its extra
            // points unlabeled rather than erroring -- same "a normal
            // state to be in, not an error" stance as ListView's
            // out-of-range slots.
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

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces this chart's <svg> markup for its current data.
            //
            // Deliberately NOT keyed per-element internally: the whole
            // chart is one leaf VNode, so any data change re-sends the
            // full (small -- a few KB of SVG path data) markup as one
            // SetOutputOp rather than a pile of per-bar/per-point patches.
            // Finer-grained keying would only pay off if a chart changed
            // one bar at a time, which isn't how chart data typically
            // moves; a whole new dataset is the normal case, and that's a
            // full replace either way.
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
    // public widget API (nothing outside this catalog's own .cpp files
    // should call it directly).
    namespace detail {
        // Draws everything inside a chart's plot area -- gridlines, bars,
        // line/points, pie slices, axis labels, legend -- as inner SVG
        // markup with NO outer <svg ...>...</svg> wrapper: the caller
        // owns that (its id, dimensions, Style, and Attributes differ per
        // widget), this owns only the data-driven drawing that Chart and
        // LiveChart would otherwise duplicate byte-for-byte. Pulled out
        // of Chart::build() verbatim, not reimplemented -- see Chart.cpp
        // for the actual logic and its own inline commentary.
        //
        // @param lastLinePointsOut When non-null and `kind` is Line,
        //        filled with the final on-screen (x, y) pixel coordinate
        //        of each series' most recent point, in series order --
        //        what LiveChart needs to draw a "new data just arrived"
        //        pulse without recomputing this chart's own padding/scale
        //        math a second time. Left untouched for Bar/Pie (a pulse
        //        on a bar or a pie slice isn't a well-defined single
        //        point the same way a line's newest sample is).
        std::string renderChartInner(
            Chart::Kind kind, float widthPx, float heightPx,
            const std::vector<std::string>& labels, const std::vector<Chart::Series>& series,
            bool showAxis, bool showLegend,
            std::vector<std::pair<float, float>>* lastLinePointsOut = nullptr);
    } // namespace detail
} // widgets
// lumina

#endif //PROJECT_CHART_H
