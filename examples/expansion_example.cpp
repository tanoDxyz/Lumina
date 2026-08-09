// Expansion: a collapsible section -- one State<bool> holding whether it's
// expanded, and an Expansion whose body is only ever sent to the client
// while open. Same shape as button_example.cpp (see that file's own top
// comment for the general pattern every widget-gallery example follows):
// runExpansionDsl() and runExpansionExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Expansion::onClick() (see lumina/core/EventBinding.h) registers the
// click handler directly at the section's own declaration, in place of a
// separate `server.events().on("advanced-expansion", "click", ...)` call
// elsewhere in the file -- works identically in both styles below. Unlike
// Tabs/Menu/RadioGroup/Chip, clicking Expansion's header reports no value
// at all (see Expansion.h's own doc comment): there's only ever one thing
// a click on it can mean -- toggle -- so the handler below ignores its
// (unused) string argument entirely and just flips the State<bool>.
//
// The body content is built as a plain lumina::core::VNode rather than a
// Label widget, for the same reason tabs_example.cpp's tab panels are:
// a Label constructed as a nested temporary inside
// Expansion(...).setContent(...), itself written inside a Column's
// builder body, would auto-register *twice* via lumina/core/Builder.h's
// mechanism -- once as the section's actual body (passed explicitly to
// setContent) and once more, unwanted, as a stray direct child of that
// Column. A bare VNode has no such destructor, so it only ever ends up
// where it's explicitly placed.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/core/VNode.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Expansion.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Expansion;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runExpansionDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> expanded(false);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Expansion::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onClick() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real click could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                Expansion("advanced-expansion", "What's inside?", expanded.get())
                    .setContent(lumina::core::VNode("advanced-expansion-body", "Nothing scary -- just a few advanced settings."))
                    .onClick([&expanded](const std::string&) {
                        expanded.update([](bool value) { return !value; });
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on expanded changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, expanded);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runExpansionDsl() line for line.
    int runExpansionExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> expanded(false);

        auto buildUi = [&] {
            Expansion advancedExpansion("advanced-expansion", "What's inside?", expanded.get());
            advancedExpansion.setContent(
                lumina::core::VNode("advanced-expansion-body", "Nothing scary -- just a few advanced settings."));
            advancedExpansion.onClick([&expanded](const std::string&) {
                expanded.update([](bool value) { return !value; });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(advancedExpansion.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runExpansionDsl() above -- see its own
        // comment for what renderOn() is actually doing.
        server.renderOn(buildUi, expanded);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runExpansionDsl, runExpansionExplicit);
}
