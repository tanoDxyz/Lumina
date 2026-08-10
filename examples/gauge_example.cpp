// Gauge: a manual gauge (a Slider drives its value directly) next to a
// live one (Server::runEvery() drives it, same pattern as
// live_chart_example.cpp), side by side, to show both the common
// (State<T>-driven) shape and the timer-driven shape in one file. Same
// no-`--style` exception as live_chart_example.cpp for the live one only
// -- the manual gauge is plain State<T>, both styles would be identical,
// so this file skips the dsl/explicit split entirely rather than
// half-applying it.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Gauge.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Slider.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Gauge;
using lumina::widgets::Label;
using lumina::widgets::Slider;

int main(int argc, char** argv) {
    auto config = lumina::config::ConfigLoader::load(argc, argv);

    lumina::core::State<double> manualValue(42.0);

    // The live gauge's own value lives here, not in a State<T> -- see
    // live_chart_example.cpp's own top comment for why a timer-driven
    // widget's data is a long-lived local rather than State<T>-rebuilt.
    // Gauge itself has no such requirement (it's a plain leaf, no
    // internal history to preserve) -- this is just the value CPU
    // reading the live gauge displays, tracked the same way
    // live_chart_example.cpp tracks its own synthetic samples.
    double liveValue = 50.0;
    std::uint64_t liveTick = 0;

    auto buildUi = [&] {
        return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
            Label("manual-label", "Manual (Slider-driven)");
            Slider("manual-slider", 0, 100, manualValue.get()).onChange([&](const std::string& value) {
                try {
                    manualValue.set(std::clamp(std::stod(value), 0.0, 100.0));
                } catch (const std::exception&) {
                }
            });
            Gauge("manual-gauge", manualValue.get(), 0.0, 100.0)
                .setUnit("%")
                .setZones({
                    {.upTo = 60.0, .color = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c)},
                    {.upTo = 85.0, .color = lumina::style::Color::rgb(0xee, 0xae, 0x5c)},
                    {.upTo = 100.0, .color = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a)},
                });

            Label("live-label", "Live (Server::runEvery()-driven)");
            Gauge("live-gauge", liveValue, 0.0, 100.0).setUnit("%").setZones({
                {.upTo = 70.0, .color = lumina::style::Color::rgb(0x4c, 0x8d, 0xff)},
                {.upTo = 100.0, .color = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a)},
            });
        }).build();
    };

    lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
    server.renderOn(buildUi, manualValue);

    server.runEvery(std::chrono::milliseconds(600), [&] {
        ++liveTick;
        const double jitter = static_cast<double>((liveTick * 2654435761ull) % 1000) / 1000.0 - 0.5;
        liveValue = std::clamp(50.0 + 35.0 * std::sin(static_cast<double>(liveTick) * 0.15) + jitter * 8.0, 0.0,
                               100.0);
        server.renderAll(buildUi);
    });

    server.runWithSignalHandling();
    return 0;
}
