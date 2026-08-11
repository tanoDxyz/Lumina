// Tooltip: a variant of button_example.cpp's click-counter demo -- one
// State<int>, one Label showing it, one Button that increments it,
// wrapped in a Tooltip that reveals a hint on hover. Like every widget
// example: runTooltipDsl()/runTooltipExplicit() build and serve the same
// app two ways, picked by main() via `--style=dsl|explicit` (default:
// dsl) through support/ExampleCli.h.
//
// Tooltip is a decorator -- .wrap(content) takes another widget's built
// VNode and returns a new, positioned VNode with the hover label
// alongside it. It declares no destructor, so unlike Button/Label/etc it
// never auto-registers with an active builder scope; wrap()'s result must
// be added to the tree explicitly. In runTooltipDsl() that means building
// and wrapping the Button *before* entering the Column's builder scope,
// then registering the wrapped VNode via
// `lumina::core::registerWithCurrentParent()` -- building the Button as
// its own bare statement inside that scope would add a second, unwrapped
// copy alongside the tooltip-wrapped one.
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
    // Builder DSL version: bare `Widget(...)` statements inside Column's
    // body lambda attach themselves as children automatically. See
    // lumina/core/Builder.h for the mechanism -- and this file's top
    // comment for why the tooltip-wrapped button needs a different
    // approach.
    int runTooltipDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            // Built before the Column below starts its builder scope --
            // see this file's top comment for why.
            lumina::core::VNode wrappedButton =
                Tooltip("inc-btn-tooltip", "Click to increment the counter")
                    .wrap(Button("inc-btn", "Increment")
                              .onClick([&clickCount](const std::string&) {
                                  clickCount.update([](int value) { return value + 1; });
                              })
                              .build());

            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count", "Count: " + std::to_string(clickCount.get()));
                // Tooltip::wrap()'s result has no auto-registering
                // destructor, so it's registered explicitly.
                lumina::core::registerWithCurrentParent(std::move(wrappedButton));
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // No auto-registration concerns here (the explicit style never
    // activates a builder scope), so the tooltip-wrapped button is just
    // another value handed to `.addChild()`. Compare against
    // runTooltipDsl() line for line.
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

        server.renderOn(buildUi, clickCount);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTooltipDsl, runTooltipExplicit);
}
