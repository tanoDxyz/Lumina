// TimePicker: a clock-time field -- one State<std::string> (an "HH:MM"
// 24-hour string, the same format <input type="time"> uses on both sides
// of the wire), one Label reflecting it, one TimePicker that sets it.
// Like every widget example: runTimePickerDsl()/runTimePickerExplicit()
// build and serve the same app two ways, picked by main() via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/TimePicker.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::TimePicker;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runTimePickerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedTime("09:30");

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("time-status", "Selected: " + selectedTime.get());
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op.
                TimePicker("alarm", selectedTime.get())
                    .onChange([&selectedTime](const std::string& value) {
                        selectedTime.set(value);
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, selectedTime);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runTimePickerDsl() line for line.
    int runTimePickerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedTime("09:30");

        auto buildUi = [&] {
            Label statusLabel("time-status", "Selected: " + selectedTime.get());
            TimePicker alarmPicker("alarm", selectedTime.get());
            alarmPicker.onChange([&selectedTime](const std::string& value) {
                selectedTime.set(value);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(alarmPicker.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, selectedTime);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTimePickerDsl, runTimePickerExplicit);
}
