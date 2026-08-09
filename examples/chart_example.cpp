// Chart: all three chart kinds (Line, Bar, Pie) over one shared,
// live-mutating dataset -- Buttons that add/remove/regenerate data points,
// with every chart re-rendering through the normal diff/patch pipeline on
// each change. Same shape as button_example.cpp (see that file's own top
// comment for the general pattern every widget-gallery example follows):
// runChartDsl() and runChartExplicit() build and serve the identical app
// two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// The point this example is really making: a Chart is *plain SVG markup
// generated server-side* (see Chart.h's own doc comment for why it's not
// a client-side charting library), so "the data changed" is the exact same
// State<T> -> rebuild -> diffTrees -> patch round trip every other widget
// here uses. Nothing chart-specific exists anywhere in the client.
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

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column/Row's body lambda, attaches itself as a child automatically
    // -- no `.addChild()` call anywhere below. See lumina/core/Builder.h
    // for the mechanism, and its own @warning for the one sharp edge (a
    // *named* local registers when it goes out of scope, not at the line
    // it's declared) worth knowing before reaching for this on a bigger
    // tree.
    int runChartDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<double>> revenue(std::vector<double>{45, 62, 38, 71, 55, 80});
        lumina::core::State<int> seed(0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here). Every
        // chart below is rebuilt from `revenue` on each call, which is
        // exactly what makes a data change show up on screen.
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

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on either state changing, and also on every
        // connection open/close" into one call -- equivalent to the
        // explicit subscribe()+onConnectionsChanged() pair spelled out by
        // hand in button_example.cpp (examples/button_example.cpp), which
        // remains the from-scratch reference for what this convenience
        // actually does under the hood. Two states here, hence two
        // arguments -- it's variadic.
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

        // Identical wiring to runChartDsl() above -- see its own comment
        // for what Server::renderOn() actually does under the hood.
        server.renderOn(buildUi, revenue, seed);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runChartDsl, runChartExplicit);
}
