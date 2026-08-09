// Slider: a volume control -- one State<double> ranging 0-100, one Label
// reflecting it, one Slider that adjusts it. Same shape as
// button_example.cpp (see that file's own top comment for the general
// pattern every widget-gallery example follows): runSliderDsl() and
// runSliderExplicit() build and serve the identical app two different
// ways, and main() picks between them via `--style=dsl|explicit` (default:
// dsl) using the shared dispatcher in support/ExampleCli.h.
//
// Slider::onChange() (see lumina/core/EventBinding.h) registers the change
// handler directly at the slider's own declaration, in place of a separate
// `server.events().on("volume-slider", "change", ...)` call elsewhere in
// the file -- works identically in both styles below. A slider reports its
// value as a plain numeric string (see Slider.h's own doc comment), so the
// handler parses it with std::stod inside a try/catch that ignores
// malformed input rather than crash.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Slider.h"

#include "support/ExampleCli.h"

#include <exception>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Slider;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runSliderDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> volume(50.0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("slider-status", "Volume: " + std::to_string(static_cast<int>(volume.get())));
                // Slider::onChange() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onChange() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real change could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                Slider("volume-slider", 0, 100, volume.get()).onChange([&volume](const std::string& value) {
                    try {
                        volume.set(std::stod(value));
                    } catch (const std::exception&) {
                        // ignore malformed input rather than crash
                    }
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on volume changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pair spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runSliderDsl() line for line.
    int runSliderExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> volume(50.0);

        auto buildUi = [&] {
            Label statusLabel("slider-status", "Volume: " + std::to_string(static_cast<int>(volume.get())));
            Slider volumeSlider("volume-slider", 0, 100, volume.get());
            volumeSlider.onChange([&volume](const std::string& value) {
                try {
                    volume.set(std::stod(value));
                } catch (const std::exception&) {
                    // ignore malformed input rather than crash
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(volumeSlider.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runSliderDsl() above -- see its own comment
        // for what Server::renderOn() actually does under the hood.
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSliderDsl, runSliderExplicit);
}
