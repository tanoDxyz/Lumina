// Button: a click counter -- one State<int>, one Label showing it,
// one Button that increments it. This is the widget-gallery's
// reference example -- every other file in examples/ follows this
// same shape: runXDsl() and runXExplicit() build and serve the
// identical app two ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher
// in support/ExampleCli.h.
//
// Button::onClick() (see lumina/core/EventBinding.h) registers the
// click handler directly at the button's declaration, instead of a
// separate `server.events().on(...)` call elsewhere -- works
// identically whether the button is a bare temporary or a named
// local. Its handler runs on the first buildUi() call too, before the
// Server exists, which is harmless (see the comment at that call
// site).
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    // Builder DSL: a bare `Widget(...)` statement inside a body lambda
    // attaches itself as a child automatically -- no `.addChild()`
    // call below. See lumina/core/Builder.h, and its @warning: a
    // *named* local registers when it goes out of scope, not at the
    // line it's declared.
    int runButtonDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        // Called fresh on every render -- no persistent widget tree,
        // just C++ describing the page right now (see State<T>'s doc
        // comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count", "Count: " + std::to_string(clickCount.get()));
                // onClick() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server exists, so
                // this .onClick() is a no-op -- harmless, since this
                // call's only job is producing the initial HTML; every
                // later buildUi() call registers correctly.
                Button("inc-btn", "Increment").onClick([&clickCount](const std::string&) {
                    clickCount.update([](int value) { return value + 1; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Re-render every connection whenever the count changes: this
        // is what makes a click show up on screen. subscribe() fires
        // on every update(), which reruns buildUi() and diffs/patches
        // it out via renderAll() (see Server.hpp).
        clickCount.subscribe([&](int) { server.renderAll(buildUi); });

        // Also re-render when a connection joins or leaves, so a late
        // browser sees the current count instead of the tree from
        // server startup.
        server.onConnectionsChanged([&] { server.renderAll(buildUi); });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, every widget a named local attached
    // via `.addChild()`; compare against runButtonDsl() line for line.
    int runButtonExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        auto buildUi = [&] {
            Label countLabel("count", "Count: " + std::to_string(clickCount.get()));
            Button incrementButton("inc-btn", "Increment");
            incrementButton.onClick([&clickCount](const std::string&) {
                clickCount.update([](int value) { return value + 1; });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(incrementButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runButtonDsl() above.
        clickCount.subscribe([&](int) { server.renderAll(buildUi); });
        server.onConnectionsChanged([&] { server.renderAll(buildUi); });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runButtonDsl, runButtonExplicit);
}
