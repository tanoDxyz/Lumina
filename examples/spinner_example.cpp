// Spinner: a loading-state demo -- one State<bool>, a Label always
// showing "Loading..."/"Idle", and a Spinner that only exists in the tree
// while loading is true. Like every widget example:
// runSpinnerDsl()/runSpinnerExplicit() build and serve the same app two
// ways, picked by main() via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Spinner has no events of its own (see Spinner.h), so it's driven from a
// Button's onClick() instead. The Spinner child is conditionally omitted
// entirely while not loading, rather than always built and hidden with
// CSS -- an `if (loading.get())` around adding the child, in both styles
// below.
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
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` call below. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope, not
    // where it's declared).
    int runSpinnerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> loading(false);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page should look like right now
        // (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("spinner-status", loading.get() ? "Loading..." : "Idle");
                if (loading.get()) {
                    Spinner("loading-spinner");
                }
                // Button::onClick() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server below exists,
                // so this .onClick() is a harmless no-op -- it only
                // produces the initial HTML. Every later buildUi() call
                // registers the handler for real.
                Button("toggle-loading-btn", "Toggle Loading").onClick([&loading](const std::string&) {
                    loading.update([](bool v) { return !v; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see Server.hpp) folds "re-render on loading
        // change, and on every connection open/close" into one call --
        // see button_example.cpp for the equivalent spelled out by hand.
        server.renderOn(buildUi, loading);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built by hand -- each widget a named
    // local attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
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

        // Same wiring as runSpinnerDsl() above.
        server.renderOn(buildUi, loading);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSpinnerDsl, runSpinnerExplicit);
}
