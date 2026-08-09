// ProgressBar: a determinate progress fill driven entirely by server-side
// state -- one State<double> holding a 0.0-1.0 fraction, two Buttons that
// nudge it up/down by 10 percentage points, one Label showing the
// percentage, one ProgressBar showing the fill. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runProgressBarDsl() and runProgressBarExplicit() build and serve
// the identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// ProgressBar itself (see lumina/widgets/ProgressBar.h) reports no events
// of its own -- it's a pure display widget, like Label -- so it's built
// fresh from `progress.get()` on every render; both buttons only ever
// touch the State, never the bar directly. `std::clamp` keeps the value
// inside [0, 1] regardless of how many times a button is clicked in a
// row -- ProgressBar::build() would also clamp the *rendered* fill width
// on its own (see its class doc comment), but clamping the State itself
// here keeps the percentage Label's text in range too, which
// build()-level clamping alone wouldn't do.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/ProgressBar.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::ProgressBar;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runProgressBarDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> progress(0.3);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("progress-label",
                      "Progress: " + std::to_string(static_cast<int>(progress.get() * 100)) + "%");
                ProgressBar("demo-progress", progress.get());
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens before that Server exists,
                // so this first .onClick() call is a no-op; see
                // button_example.cpp's own comment at its Button() call
                // site for the full explanation of why that's harmless.
                Button("increase-btn", "+10%").onClick([&progress](const std::string&) {
                    progress.update([](double p) { return std::clamp(p + 0.1, 0.0, 1.0); });
                });
                Button("decrease-btn", "-10%").onClick([&progress](const std::string&) {
                    progress.update([](double p) { return std::clamp(p - 0.1, 0.0, 1.0); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever progress changes, and also on every
        // connection open/close" into this one call -- equivalent to the
        // subscribe() + onConnectionsChanged() pair button_example.cpp
        // spells out by hand, which remains the from-scratch reference for
        // what this convenience does under the hood.
        server.renderOn(buildUi, progress);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runProgressBarDsl() line for line.
    int runProgressBarExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> progress(0.3);

        auto buildUi = [&] {
            Label progressLabel(
                "progress-label", "Progress: " + std::to_string(static_cast<int>(progress.get() * 100)) + "%");
            ProgressBar demoProgress("demo-progress", progress.get());

            Button increaseButton("increase-btn", "+10%");
            increaseButton.onClick([&progress](const std::string&) {
                progress.update([](double p) { return std::clamp(p + 0.1, 0.0, 1.0); });
            });
            Button decreaseButton("decrease-btn", "-10%");
            decreaseButton.onClick([&progress](const std::string&) {
                progress.update([](double p) { return std::clamp(p - 0.1, 0.0, 1.0); });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(progressLabel.build());
            root.addChild(demoProgress.build());
            root.addChild(increaseButton.build());
            root.addChild(decreaseButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runProgressBarDsl() above -- see its own
        // comment, and button_example.cpp's from-scratch version, for what
        // this renderOn() call is actually doing.
        server.renderOn(buildUi, progress);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runProgressBarDsl, runProgressBarExplicit);
}
