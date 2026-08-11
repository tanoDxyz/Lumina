// Chart: all three chart kinds (Line, Bar, Pie) over one shared,
// live-mutating dataset -- Buttons that add/remove/regenerate data points,
// with every chart re-rendering through the normal diff/patch pipeline.
// Like every widget example: runChartDsl()/runChartExplicit() build and
// serve the same app two ways, picked by main() via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// The point: a Chart is plain SVG markup generated server-side (see
// Chart.h), so "the data changed" is the same State<T> -> rebuild ->
// diffTrees -> patch round trip every other widget uses. Nothing
// chart-specific exists in the client.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Chart.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Button;
using lumina::widgets::Chart;
using lumina::widgets::Label;

namespace {
    // Month labels for however many data points currently exist -- the
    // dataset below grows/shrinks at runtime, so labels are derived from
    // its current size rather than being a fixed parallel list that could
    // drift out of sync with it.
    std::vector<std::string> labelsFor(std::size_t count) {
        static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        std::vector<std::string> result;
        for (std::size_t i = 0; i < count; ++i) {
            result.emplace_back(months[i % 12]);
        }
        return result;
    }

    // A plain deterministic generator, not <random>: this example wants
    // "the numbers visibly changed" on each click, not statistical
    // quality, and a fixed formula keeps the same click sequence
    // reproducible when eyeballing a rendering change.
    double syntheticValue(std::size_t index, int seed) {
        return 20.0 + static_cast<double>((index * 37 + seed * 53) % 80);
    }

    // Builder DSL version: a bare `Widget(...)` statement inside
    // Column/Row's body lambda attaches itself as a child automatically --
    // no `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runChartDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<double>> revenue(std::vector<double>{45, 62, 38, 71, 55, 80});
        lumina::core::State<int> seed(0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now. Every
        // chart below rebuilds from `revenue` each call.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("chart-status", "Data points: " + std::to_string(revenue.get().size()));

                Row(RowProps{.id = "chart-controls", .gap = 8}, [&] {
                    Button("add-point-btn", "Add Point").onClick([&](const std::string&) {
                        revenue.update([](std::vector<double> current) {
                            current.push_back(syntheticValue(current.size(), 1));
                            return current;
                        });
                    });
                    Button("remove-point-btn", "Remove Point").onClick([&](const std::string&) {
                        // Silently a no-op on an empty dataset -- a normal
                        // state to be in, not an error, same stance as
                        // every other remove button in examples/.
                        revenue.update([](std::vector<double> current) {
                            if (!current.empty()) current.pop_back();
                            return current;
                        });
                    });
                    Button("shuffle-btn", "Regenerate").onClick([&](const std::string&) {
                        seed.update([](int s) { return s + 1; });
                        revenue.update([&seed](std::vector<double> current) {
                            for (std::size_t i = 0; i < current.size(); ++i) {
                                current[i] = syntheticValue(i, seed.get());
                            }
                            return current;
                        });
                    });
                });

                Chart("line-chart", Chart::Kind::Line, 460, 240)
                    .setLabels(labelsFor(revenue.get().size()))
                    .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});

                Chart("bar-chart", Chart::Kind::Bar, 460, 240)
                    .setLabels(labelsFor(revenue.get().size()))
                    .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});

                // Pie deliberately hides the axis (meaningless for it --
                // see Chart::setShowAxis) and uses the same data, so all
                // three views of one dataset sit side by side.
                Chart("pie-chart", Chart::Kind::Pie, 300, 240)
                    .setShowAxis(false)
                    .setLabels(labelsFor(revenue.get().size()))
                    .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // renderOn() folds "re-render on either state changing, plus on
        // every connection open/close" into one call -- see
        // button_example.cpp for the explicit subscribe()+
        // onConnectionsChanged() pair this replaces. Variadic: two states
        // here, hence two arguments.
        server.renderOn(buildUi, revenue, seed);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runChartDsl() line for line.
    int runChartExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<double>> revenue(std::vector<double>{45, 62, 38, 71, 55, 80});
        lumina::core::State<int> seed(0);

        auto buildUi = [&] {
            Label statusLabel("chart-status", "Data points: " + std::to_string(revenue.get().size()));

            Button addButton("add-point-btn", "Add Point");
            addButton.onClick([&](const std::string&) {
                revenue.update([](std::vector<double> current) {
                    current.push_back(syntheticValue(current.size(), 1));
                    return current;
                });
            });
            Button removeButton("remove-point-btn", "Remove Point");
            removeButton.onClick([&](const std::string&) {
                revenue.update([](std::vector<double> current) {
                    if (!current.empty()) current.pop_back();
                    return current;
                });
            });
            Button shuffleButton("shuffle-btn", "Regenerate");
            shuffleButton.onClick([&](const std::string&) {
                seed.update([](int s) { return s + 1; });
                revenue.update([&seed](std::vector<double> current) {
                    for (std::size_t i = 0; i < current.size(); ++i) {
                        current[i] = syntheticValue(i, seed.get());
                    }
                    return current;
                });
            });

            Row controls("chart-controls");
            controls.style().gap = 8;
            controls.addChild(addButton.build())
                .addChild(removeButton.build())
                .addChild(shuffleButton.build());

            Chart lineChart("line-chart", Chart::Kind::Line, 460, 240);
            lineChart.setLabels(labelsFor(revenue.get().size()))
                .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});

            Chart barChart("bar-chart", Chart::Kind::Bar, 460, 240);
            barChart.setLabels(labelsFor(revenue.get().size()))
                .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});

            Chart pieChart("pie-chart", Chart::Kind::Pie, 300, 240);
            pieChart.setShowAxis(false)
                .setLabels(labelsFor(revenue.get().size()))
                .addSeries({.name = "Revenue", .values = revenue.get(), .color = std::nullopt});

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(controls.build());
            root.addChild(lineChart.build());
            root.addChild(barChart.build());
            root.addChild(pieChart.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, revenue, seed);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runChartDsl, runChartExplicit);
}
