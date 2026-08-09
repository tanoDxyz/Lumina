// Spinner: a loading-state demo -- one State<bool>, one Label always
// present showing "Loading..."/"Idle", and a Spinner that only exists in
// the tree at all while loading is true. Same shape as button_example.cpp
// (see that file's own top comment for the general pattern every widget-
// gallery example follows): runSpinnerDsl() and runSpinnerExplicit() build
// and serve the identical app two different ways, and main() picks between
// them via `--style=dsl|explicit` (default: dsl) using the shared
// dispatcher in support/ExampleCli.h.
//
// Spinner has no events of its own (see Spinner.h) -- there's nothing to
// subscribe to on the widget itself, so like every other passive widget in
// this gallery it's driven from a Button's onClick() instead, exactly like
// button_example.cpp's own click handler. Conditionally omitting the
// Spinner child entirely while not loading (rather than always building it
// and hiding it with CSS) mirrors how this codebase conditionally omits a
// Dialog from the tree while closed -- an `if (loading.get())` around
// adding the child, in both styles below.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Spinner.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::Spinner;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runSpinnerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> loading(false);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("spinner-status", loading.get() ? "Loading..." : "Idle");
                if (loading.get()) {
                    Spinner("loading-spinner");
                }
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onClick() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real click could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                Button("toggle-loading-btn", "Toggle Loading").onClick([&loading](const std::string&) {
                    loading.update([](bool v) { return !v; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on loading changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pair spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, loading);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runSpinnerDsl() line for line.
    int runSpinnerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> loading(false);

        auto buildUi = [&] {
            Label statusLabel("spinner-status", loading.get() ? "Loading..." : "Idle");
            Button toggleButton("toggle-loading-btn", "Toggle Loading");
            toggleButton.onClick([&loading](const std::string&) {
                loading.update([](bool v) { return !v; });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            if (loading.get()) {
                Spinner loadingSpinner("loading-spinner");
                root.addChild(loadingSpinner.build());
            }
            root.addChild(toggleButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runSpinnerDsl() above -- see its own comment
        // for what Server::renderOn() is actually doing.
        server.renderOn(buildUi, loading);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSpinnerDsl, runSpinnerExplicit);
}
