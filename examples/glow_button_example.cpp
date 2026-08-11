// GlowButton: a click counter built as a widget that never includes,
// subclasses, or touches Button.h/Button.cpp -- proof that reporting a
// click back to the server is a public wire protocol, not something
// reserved for this catalog's own widgets:
//   1. render an element carrying `data-lumina-event="click"` (see
//      GlowButton.cpp's build()),
//   2. register a handler for (id, "click") via
//      lumina::core::registerHandlerWithCurrentEventRouter() -- the same
//      free function Button::on() itself calls (see EventBinding.h).
// GlowButton.h/.cpp copy Button's shape (constructor, style()/
// attributes(), on()/onClick(), build()) purely by convention -- there's
// no `Widget` base class to satisfy.
//
// runGlowButtonDsl() and runGlowButtonExplicit() build and serve the
// identical app two ways; main() picks via `--style=dsl|explicit`
// (default: dsl) using support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/GlowButton.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::GlowButton;
using lumina::widgets::Label;

namespace {
    int runGlowButtonDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count", "Count: " + std::to_string(clickCount.get()));

                Row(RowProps{.id = "controls", .gap = 12}, [&] {
                    // Default glow color, no pulse.
                    GlowButton("inc-btn", "Increment").onClick([&](const std::string&) {
                        clickCount.update([](int value) { return value + 1; });
                    });
                    // Second instance proving glowColor/pulse are
                    // per-instance, not shared: an amber glow that
                    // pulses while the count is even.
                    GlowButton resetButton("reset-btn", "Reset",
                                            lumina::style::Color::rgb(0xee, 0xae, 0x5c));
                    resetButton.setPulse(clickCount.get() != 0 && clickCount.get() % 2 == 0);
                    resetButton.onClick([&](const std::string&) { clickCount.set(0); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built the traditional way; compare
    // against runGlowButtonDsl() line for line.
    int runGlowButtonExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        auto buildUi = [&] {
            Label countLabel("count", "Count: " + std::to_string(clickCount.get()));

            GlowButton incrementButton("inc-btn", "Increment");
            incrementButton.onClick([&](const std::string&) {
                clickCount.update([](int value) { return value + 1; });
            });

            GlowButton resetButton("reset-btn", "Reset", lumina::style::Color::rgb(0xee, 0xae, 0x5c));
            resetButton.setPulse(clickCount.get() != 0 && clickCount.get() % 2 == 0);
            resetButton.onClick([&](const std::string&) { clickCount.set(0); });

            Row controls("controls");
            controls.style().gap = 12;
            controls.addChild(incrementButton.build()).addChild(resetButton.build());

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(controls.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runGlowButtonDsl, runGlowButtonExplicit);
}
