// Knob: a rotary single-value input -- one State<double>, one Knob, one
// Label showing the current value. The only widget here built on the
// pointer-drag primitive (see www/index.html's `data-lumina-drag`) rather
// than click/change/scroll. Like every widget example:
// runKnobDsl()/runKnobExplicit() build and serve the same app two ways,
// picked by main() via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Click and drag anywhere around the knob -- the value tracks the
// pointer's angle live while dragging, not just on release.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Knob.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>
#include <utility>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Knob;
using lumina::widgets::Label;

namespace {
    constexpr float kKnobSize = 100.0f;

    // Knob never parses its own "x,y" drag payload (see Knob.h's own top
    // comment) -- this is the one-line split every consumer does, the
    // same "caller does the one-line parse" stance Calendar's own
    // onNavigate()/"YYYY-MM" value takes.
    std::pair<double, double> parseXY(const std::string& value) {
        const auto commaPos = value.find(',');
        return {std::stod(value.substr(0, commaPos)), std::stod(value.substr(commaPos + 1))};
    }

    int runKnobDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> volume(50.0);

        // Wired to both "drag" (continuous, throttled client-side -- see
        // www/index.html's own doc comment) and "dragend" (the final
        // position, guaranteed to arrive even if it lands inside a
        // throttle window that would have swallowed a "drag" report) so
        // the committed value is always accurate at the end of a
        // gesture, not just approximately so.
        auto handleDrag = [&volume](const std::string& payload) {
            const auto [x, y] = parseXY(payload);
            volume.set(Knob::valueForPointerPosition(x, y, kKnobSize, kKnobSize, 0.0, 100.0));
        };

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("volume-label", "Volume: " + std::to_string(static_cast<int>(volume.get())));

                Knob volumeKnob("volume-knob", volume.get(), 0.0, 100.0, kKnobSize, kKnobSize);
                volumeKnob.onDrag(handleDrag);
                volumeKnob.onDragEnd(handleDrag);
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runKnobDsl() line for line.
    int runKnobExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> volume(50.0);

        auto handleDrag = [&volume](const std::string& payload) {
            const auto [x, y] = parseXY(payload);
            volume.set(Knob::valueForPointerPosition(x, y, kKnobSize, kKnobSize, 0.0, 100.0));
        };

        auto buildUi = [&] {
            Label volumeLabel("volume-label", "Volume: " + std::to_string(static_cast<int>(volume.get())));

            Knob volumeKnob("volume-knob", volume.get(), 0.0, 100.0, kKnobSize, kKnobSize);
            volumeKnob.onDrag(handleDrag);
            volumeKnob.onDragEnd(handleDrag);

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(volumeLabel.build());
            root.addChild(volumeKnob.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runKnobDsl, runKnobExplicit);
}
