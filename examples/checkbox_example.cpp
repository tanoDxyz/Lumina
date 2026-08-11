// Checkbox: a subscribe toggle -- one State<bool>, one Label reflecting it,
// one Checkbox that flips it. Like every widget example:
// runCheckboxDsl()/runCheckboxExplicit() build and serve the same app two
// ways, picked by main() via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// A checkbox's HTML `.value` is always the fixed string "on", so the
// client reads `.checked` instead and reports it as the literal string
// "true"/"false" -- the handler compares against that rather than parsing
// a number.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Checkbox.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Checkbox;
using lumina::widgets::Label;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runCheckboxDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> subscribed(false);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("checkbox-status", subscribed.get() ? "Subscribed" : "Not subscribed");
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                Checkbox("subscribe-checkbox", "Subscribe to updates", subscribed.get())
                    .onChange([&subscribed](const std::string& value) {
                        subscribed.set(value == "true");
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Folds "re-render on subscribed changing, plus on connection
        // open/close" into one call -- see button_example.cpp for the
        // explicit subscribe()+onConnectionsChanged() pair this replaces.
        server.renderOn(buildUi, subscribed);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runCheckboxDsl() line for line.
    int runCheckboxExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> subscribed(false);

        auto buildUi = [&] {
            Label statusLabel("checkbox-status", subscribed.get() ? "Subscribed" : "Not subscribed");
            Checkbox subscribeCheckbox("subscribe-checkbox", "Subscribe to updates", subscribed.get());
            subscribeCheckbox.onChange([&subscribed](const std::string& value) {
                subscribed.set(value == "true");
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(subscribeCheckbox.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, subscribed);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runCheckboxDsl, runCheckboxExplicit);
}
