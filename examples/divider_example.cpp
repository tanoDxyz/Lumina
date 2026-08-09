// Divider: two static sections separated by a horizontal rule. Unlike every
// other file in this gallery (see button_example.cpp's own top comment for
// the general two-function/two-style pattern all of them follow), this demo
// has no State and no events at all -- Divider itself is purely visual
// (see Divider.h) and there is nothing here to toggle or advance, so the
// tree runDividerDsl()/runDividerExplicit() build is intentionally static.
// This example exists to show how Divider looks and build()s, not to
// demonstrate reactivity; runDividerDsl() and runDividerExplicit() still
// build and serve the identical app two different ways, and main() picks
// between them via `--style=dsl|explicit` (default: dsl) using the shared
// dispatcher in support/ExampleCli.h.
//
// Divider.cpp emits a 1px-tall div with no background color of its own
// (see its doc comment) -- without style().background, the rule would be
// perfectly real but invisible against the page background, so this is one
// of the couple of widgets in this gallery where setting that one field is
// the minimum needed for the demo to show anything at all.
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
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runDividerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        // Called once to produce the page's HTML -- there's no State here
        // and the tree never changes after construction, so unlike every
        // other example in this gallery there's nothing to re-render on;
        // buildUi still exists as a plain lambda purely so both
        // constructing the Server below and reusing the exact same tree-
        // building code stay consistent with the rest of the gallery.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("section-one", "Section One: introduction text goes here.");
                {
                    // Named local, wrapped in its own block per
                    // Builder.h's guidance, so it registers exactly where
                    // it appears rather than at the end of the lambda
                    // body -- needed here because setting style() takes a
                    // second statement, unlike a bare temporary's fluent
                    // chain.
                    Divider divider("section-divider");
                    divider.style().background = Color::rgb(200, 200, 200);
                }
                Label("section-two", "Section Two: more text after the rule.");
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // No State here -- the tree never changes after construction, so
        // there's nothing to re-render on. Still need the Server actually
        // running to serve the page at all.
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

        // No State here -- the tree never changes after construction, so
        // there's nothing to re-render on. Still need the Server actually
        // running to serve the page at all.
        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runDividerDsl, runDividerExplicit);
}
