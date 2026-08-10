// GlowButton: the worked answer to "what if I want a button but don't want
// to use Button?" -- a click counter, same shape as button_example.cpp's
// own (its reference example, see that file's top comment), but every
// widget below is GlowButton, a class that never includes, subclasses, or
// otherwise touches Button.h/Button.cpp at all.
//
// What makes that possible: reporting a click back to the server is a
// *public* wire protocol, not something reserved for this catalog's own
// widgets --
//   1. render a real HTML element carrying `data-lumina-event="click"`
//      (see GlowButton.cpp's build() -- it's one attribute on a <button>),
//   2. register a handler for (this element's id, "click") with whatever
//      EventRouter is current, via the same
//      lumina::core::registerHandlerWithCurrentEventRouter() Button::on()
//      itself calls (see lumina/core/EventBinding.h -- it's a free
//      function, not a private detail Button owns),
// and that's the entire contract. GlowButton.h/.cpp copy Button's own
// shape (constructor, style()/attributes() accessors, on()/onClick(),
// build() -> VNode, a destructor that auto-attaches under the builder
// DSL) not because anything *requires* that shape -- there is no `Widget`
// base class to implement, no interface to satisfy -- but because it's
// the shape every widget in this catalog already converged on, and there
// was no reason to invent a different one just to prove independence
// from Button specifically.
//
// Same shape as every other widget-gallery example: runGlowButtonDsl()
// and runGlowButtonExplicit() build and serve the identical app two
// different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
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
                    // A second instance proving glowColor/pulse are real
                    // per-instance state, not a shared default: a warm
                    // amber glow that breathes while the count is even,
                    // just to show setPulse()/setGlowColor() both work.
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

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runGlowButtonDsl() line for line.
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
