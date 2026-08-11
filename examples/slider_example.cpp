// Slider: a volume control -- one State<double> (0-100), a Label
// reflecting it, a Slider that adjusts it. Like every widget example:
// runSliderDsl()/runSliderExplicit() build and serve the same app two
// ways, picked by main() via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Slider::onChange() (see lumina/core/EventBinding.h) registers at the
// widget's own declaration. A slider reports its value as a plain numeric
// string, parsed here with std::stod inside a try/catch that ignores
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
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` call below. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope, not
    // where it's declared).
    int runSliderDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> volume(50.0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page should look like right now
        // (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("slider-status", "Volume: " + std::to_string(static_cast<int>(volume.get())));
                // Slider::onChange() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server below exists,
                // so this .onChange() is a harmless no-op -- it only
                // produces the initial HTML. Every later buildUi() call
                // registers the handler for real.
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

        // Server::renderOn() (see Server.hpp) folds "re-render on volume
        // change, and on every connection open/close" into one call --
        // see button_example.cpp for the equivalent spelled out by hand.
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built by hand -- each widget a named
    // local attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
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

        // Same wiring as runSliderDsl() above.
        server.renderOn(buildUi, volume);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSliderDsl, runSliderExplicit);
}
