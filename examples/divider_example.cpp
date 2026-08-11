// Divider: two static sections separated by a horizontal rule. Unlike
// every other example here, this demo has no State and no events --
// Divider is purely visual (see Divider.h) and there's nothing to toggle
// or advance, so the tree runDividerDsl()/runDividerExplicit() build is
// intentionally static. Still follows the same two-function/two-style
// shape as every example here: main() picks between them via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Divider.cpp emits a 1px-tall div with no background color of its own
// -- without style().background, the rule would be real but invisible
// against the page background, so setting that one field is the minimum
// needed for the demo to show anything at all.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Divider.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::style::Color;
using lumina::widgets::Divider;
using lumina::widgets::Label;

namespace {
    // Builder DSL version: a bare `Widget(...)` inside a Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runDividerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        // Called once to produce the page's HTML -- no State here and
        // the tree never changes, so there's nothing to re-render on;
        // buildUi still exists as a plain lambda to stay consistent
        // with the rest of the gallery.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("section-one", "Section One: introduction text goes here.");
                {
                    // Named local, wrapped in its own block per
                    // Builder.h's guidance, so it registers where it
                    // appears rather than at the end of the lambda body
                    // -- needed here since setting style() takes a
                    // second statement.
                    Divider divider("section-divider");
                    divider.style().background = Color::rgb(200, 200, 200);
                }
                Label("section-two", "Section Two: more text after the rule.");
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // No State here -- nothing to re-render on. Still need the
        // Server running to serve the page at all.
        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree; compare
    // against runDividerDsl() line for line.
    int runDividerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        auto buildUi = [&] {
            Label sectionOne("section-one", "Section One: introduction text goes here.");
            Divider sectionDivider("section-divider");
            sectionDivider.style().background = Color::rgb(200, 200, 200);
            Label sectionTwo("section-two", "Section Two: more text after the rule.");

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(sectionOne.build());
            root.addChild(sectionDivider.build());
            root.addChild(sectionTwo.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // No State here -- nothing to re-render on. Still need the
        // Server running to serve the page at all.
        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runDividerDsl, runDividerExplicit);
}
