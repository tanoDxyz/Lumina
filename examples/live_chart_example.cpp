// LiveChart: a streaming metrics chart fed by its own background timer,
// not by user interaction -- the "live data" case Chart.h's own doc
// comment gestures at (SVG markup that re-renders through the normal
// diff/patch pipeline) but chart_example.cpp never actually drives from a
// timer. Simulates a two-series CPU%/Memory% monitor: Server::runEvery()
// fires every 700ms, always already on the event-loop thread (see its own
// doc comment in Server.hpp for why that's the whole point of reaching
// for it over a hand-rolled TickBroadcaster), pushes one new sample into
// the chart's rolling window, and lets the usual State<T> subscriber path
// re-render.
//
// Unlike every other widget file in this catalog (see examples/README.md),
// this one does NOT offer a --style=dsl|explicit choice: LiveChart's
// rolling window is itself the persistent state -- it mutates in place via
// push() rather than being rebuilt fresh from a State<T> snapshot on every
// render (see LiveChart.h's own doc comment) -- which makes it a
// genuinely different shape from every State<T>-driven example here, the
// same reason Divider and Link are documented exceptions.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/LiveChart.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::LiveChart;

namespace {
    // Deterministic synthetic CPU/memory samples -- a smooth sine base
    // plus a cheap pseudo-random jitter term, not <random>: this example
    // wants a believable-looking live signal, not statistical quality,
    // same reasoning as chart_example.cpp's own syntheticValue().
    double syntheticSample(std::uint64_t tick, double phase, double amplitude, double midpoint) {
        const double jitter = static_cast<double>((tick * 2654435761ull) % 1000) / 1000.0 - 0.5;
        return midpoint + amplitude * std::sin(static_cast<double>(tick) * 0.18 + phase) + jitter * 6.0;
    }
} // namespace

int main(int argc, char** argv) {
    auto config = lumina::config::ConfigLoader::load(argc, argv);

    // The chart's rolling window lives here, not in a State<T> -- see
    // this file's own top comment. `metrics` is mutated in place by the
    // ticker below and simply read (via .build()) by every render.
    LiveChart metrics("metrics-chart", LiveChart::Kind::Line, /*capacity=*/30, 560, 260);
    metrics.addSeries({.name = "CPU %"});
    metrics.addSeries({.name = "Mem %"});

    lumina::core::State<bool> streaming(true);
    lumina::core::State<std::uint64_t> sampleCount(0);

    auto buildUi = [&] {
        return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
            Label("status-label",
                  std::format("{} -- {} samples received",
                               streaming.get() ? "Streaming" : "Paused", sampleCount.get()));

            Row(RowProps{.id = "controls", .gap = 8}, [&] {
                Button("toggle-btn", streaming.get() ? "Pause" : "Resume").onClick([&](const std::string&) {
                    streaming.update([](bool s) { return !s; });
                });
            });

            // Not a bare `LiveChart(...)` temporary: that would construct
            // a fresh, empty ring buffer on every render (exactly what
            // Chart's own DSL idiom wants, and exactly what a *live*
            // chart must not do). `metrics` is declared once above and
            // outlives every render, so its already-built VNode is
            // registered directly here instead.
            lumina::core::registerWithCurrentParent(metrics.build());
        }).build();
    };

    lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
    server.renderOn(buildUi, streaming, sampleCount);

    // `tick` here is just a local counter (runEvery()'s callback takes no
    // argument -- see its own doc comment for why: unlike a raw
    // TickBroadcaster, its whole job is guaranteeing the event-loop-thread
    // hop, not passing a tick count through). Always runs already on the
    // event-loop thread, so this touches `metrics`/`streaming`/`sampleCount`
    // directly -- no defer() wrapper needed here the way the pre-runEvery()
    // version of this file needed one.
    std::uint64_t tick = 0;
    server.runEvery(std::chrono::milliseconds(700), [&] {
        ++tick;
        if (!streaming.get()) return;
        const double cpu = std::clamp(syntheticSample(tick, 0.0, 22.0, 45.0), 0.0, 100.0);
        const double mem = std::clamp(syntheticSample(tick, 1.7, 15.0, 60.0), 0.0, 100.0);
        metrics.push(std::format("t{}", tick), std::vector<double>{cpu, mem});
        // sampleCount's own State<T> subscriber (wired via renderOn()
        // above) is what actually triggers the re-render -- pushed
        // *before* this line so the render it triggers already reflects
        // the new point, with no separate explicit renderAll() call
        // needed here.
        sampleCount.update([](std::uint64_t n) { return n + 1; });
    });

    server.runWithSignalHandling();
    return 0;
}
