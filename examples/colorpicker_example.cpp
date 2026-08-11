// ColorPicker: a color swatch field -- one State<std::string> (a
// "#rrggbb" hex string, the format <input type="color"> itself uses on
// both sides of the wire, see ColorPicker.h), one Label reflecting it,
// one ColorPicker that sets it. Same shape as every example here:
// runColorPickerDsl() and runColorPickerExplicit() build and serve the
// identical app two ways; main() picks via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// ColorPicker::onChange() (see lumina/core/EventBinding.h) registers the
// change handler directly at the picker's own declaration, in place of a
// separate `server.events().on("accent-color", "change", ...)` call
// elsewhere in the file -- works identically in both styles below.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/ColorPicker.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::ColorPicker;
using lumina::widgets::Label;

namespace {
    // Builder DSL version: a bare `Widget(...)` inside a Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runColorPickerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedColor("#4c8dff");

        // Called fresh on every render -- no persistent widget tree,
        // just plain C++ describing what the page should look like
        // right now (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("color-status", "Selected: " + selectedColor.get());
                // This first buildUi() call happens before the Server
                // exists (it's passed to the Server constructor below),
                // so this .onChange() registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                ColorPicker("accent-color", selectedColor.get())
                    .onChange([&selectedColor](const std::string& value) {
                        selectedColor.set(value);
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() re-renders on selectedColor changing and on
        // every connection open/close, in one call (see Server.hpp);
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out in button_example.cpp.
        server.renderOn(buildUi, selectedColor);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runColorPickerDsl() line for line.
    int runColorPickerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> selectedColor("#4c8dff");

        auto buildUi = [&] {
            Label statusLabel("color-status", "Selected: " + selectedColor.get());
            ColorPicker accentPicker("accent-color", selectedColor.get());
            accentPicker.onChange([&selectedColor](const std::string& value) {
                selectedColor.set(value);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(accentPicker.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same wiring as runColorPickerDsl() above.
        server.renderOn(buildUi, selectedColor);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runColorPickerDsl, runColorPickerExplicit);
}
