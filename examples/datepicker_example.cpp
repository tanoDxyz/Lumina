// DatePicker: a calendar date field -- one State<std::string> (an
// ISO-8601 "YYYY-MM-DD" string, the format <input type="date"> itself
// uses on both sides of the wire, see DatePicker.h), one Label
// reflecting it, one DatePicker that sets it. Same shape as every
// example here: runDatePickerDsl() and runDatePickerExplicit() build
// and serve the identical app two ways; main() picks via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// DatePicker::onChange() (see lumina/core/EventBinding.h) registers the
// change handler directly at the picker's own declaration, in place of a
// separate `server.events().on("birthday", "change", ...)` call elsewhere
// in the file -- works identically in both styles below.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/DatePicker.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::DatePicker;
using lumina::widgets::Label;

namespace {
    // Builder DSL version: a bare `Widget(...)` inside a Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runDatePickerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedDate("2026-08-08");

        // Called fresh on every render -- no persistent widget tree,
        // just plain C++ describing what the page should look like
        // right now (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("date-status", "Selected: " + selectedDate.get());
                // This first buildUi() call happens before the Server
                // exists (it's passed to the Server constructor below),
                // so this .onChange() registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                DatePicker("birthday", selectedDate.get())
                    .onChange([&selectedDate](const std::string& value) {
                        selectedDate.set(value);
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() re-renders on selectedDate changing and on
        // every connection open/close, in one call (see Server.hpp);
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out in button_example.cpp.
        server.renderOn(buildUi, selectedDate);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runDatePickerDsl() line for line.
    int runDatePickerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedDate("2026-08-08");

        auto buildUi = [&] {
            Label statusLabel("date-status", "Selected: " + selectedDate.get());
            DatePicker birthdayPicker("birthday", selectedDate.get());
            birthdayPicker.onChange([&selectedDate](const std::string& value) {
                selectedDate.set(value);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(birthdayPicker.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same wiring as runDatePickerDsl() above.
        server.renderOn(buildUi, selectedDate);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runDatePickerDsl, runDatePickerExplicit);
}
