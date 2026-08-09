// Tooltip: a variant of button_example.cpp's own click-counter demo,
// specifically to demonstrate Tooltip -- one State<int>, one Label showing
// it, one Button that increments it, wrapped in a Tooltip that reveals a
// hint on hover. Same shape as button_example.cpp's own top comment
// describes for every widget-gallery example: runTooltipDsl() and
// runTooltipExplicit() build and serve the identical app two different
// ways, and main() picks between them via `--style=dsl|explicit` (default:
// dsl) using the shared dispatcher in support/ExampleCli.h.
//
// The one thing worth calling out that button_example.cpp doesn't need to:
// per Tooltip.h's own class doc comment, Tooltip is a *decorator* --
// .wrap(content) takes another widget's already-built VNode and returns a
// new, positioned VNode carrying the tooltip's own id, with the hover
// label appended alongside it. Unlike Button/Dialog/Label/ProgressBar/
// Table/ListView, Tooltip declares no destructor of its own, so it never
// auto-registers itself (or its wrapped content) with an active builder
// scope the way those widgets do (see lumina/core/Builder.h) -- wrap()'s
// result has to be added to the tree explicitly either way. In
// runTooltipDsl() below that means building the Button (as a nested
// temporary, never left as its own bare statement) and wrapping it
// *before* entering the Column's builder scope, then registering the
// already-wrapped VNode with `lumina::core::registerWithCurrentParent()`
// from inside the body -- building the Button as a bare statement of its
// own inside that scope instead would let its own auto-registering
// destructor add a second, unwrapped copy of the button alongside the
// tooltip-wrapped one.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/core/State.h"
#include "lumina/core/VNode.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Tooltip.h"

#include "support/ExampleCli.h"

#include <string>
#include <utility>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::Tooltip;

namespace {
    // Builder DSL version: bare `Widget(...)` statements, written inside
    // Column's body lambda, attach themselves as children automatically.
    // See lumina/core/Builder.h for the mechanism -- and this file's top
    // comment for why the tooltip-wrapped button needs a different
    // approach than every other widget-gallery example's straightforward
    // bare-temporary chain.
    int runTooltipDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            // Built *before* the Column below starts its builder scope --
            // see this file's top comment for why. Button::onClick()
            // registers with whatever Server is *currently running* (see
            // EventBinding.h) regardless of builder-scope state; this
            // first buildUi() call happens before that Server exists, so
            // this first .onClick() call is a no-op, same as
            // button_example.cpp's own Button() call site.
            lumina::core::VNode wrappedButton =
                Tooltip("inc-btn-tooltip", "Click to increment the counter")
                    .wrap(Button("inc-btn", "Increment")
                              .onClick([&clickCount](const std::string&) {
                                  clickCount.update([](int value) { return value + 1; });
                              })
                              .build());

            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count", "Count: " + std::to_string(clickCount.get()));
                // See this file's top comment: Tooltip::wrap()'s result
                // is a plain VNode with no auto-registering destructor of
                // its own, so it's registered with the active builder
                // scope explicitly.
                lumina::core::registerWithCurrentParent(std::move(wrappedButton));
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever clickCount changes, and also on every
        // connection open/close" into this one call -- equivalent to the
        // subscribe() + onConnectionsChanged() pair button_example.cpp
        // spells out by hand, which remains the from-scratch reference for
        // what this convenience does under the hood.
        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. No auto-registration concerns here at all
    // (the explicit style never activates a builder scope in the first
    // place), so the tooltip-wrapped button is simply another value handed
    // to `.addChild()`. Produces an identical VNode tree and identical
    // wire behavior; compare against runTooltipDsl() line for line.
    int runTooltipExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        auto buildUi = [&] {
            Label countLabel("count", "Count: " + std::to_string(clickCount.get()));

            Button incrementButton("inc-btn", "Increment");
            incrementButton.onClick([&clickCount](const std::string&) {
                clickCount.update([](int value) { return value + 1; });
            });

            Tooltip incrementTooltip("inc-btn-tooltip", "Click to increment the counter");
            lumina::core::VNode wrappedButton = incrementTooltip.wrap(incrementButton.build());

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(std::move(wrappedButton));
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runTooltipDsl() above -- see its own comment,
        // and button_example.cpp's from-scratch version, for what this
        // renderOn() call is actually doing.
        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTooltipDsl, runTooltipExplicit);
}
