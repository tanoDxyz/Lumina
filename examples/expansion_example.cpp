// Expansion: a collapsible section -- one State<bool> holding whether it's
// expanded, and an Expansion whose body is only ever sent to the client
// while open. Same shape as every example here: runExpansionDsl() and
// runExpansionExplicit() build and serve the identical app two ways;
// main() picks via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Expansion::onClick() (see lumina/core/EventBinding.h) registers the
// click handler directly at the section's own declaration, in place of a
// separate `server.events().on("advanced-expansion", "click", ...)` call
// elsewhere in the file. Unlike Tabs/Menu/RadioGroup/Chip, clicking
// Expansion's header reports no value at all (see Expansion.h) -- a
// click on it only ever means toggle -- so the handler below ignores its
// (unused) string argument and just flips the State<bool>.
//
// The body content is built as a plain lumina::core::VNode rather than a
// Label widget: a Label constructed as a nested temporary inside
// Expansion(...).setContent(...), itself inside a Column's builder body,
// would auto-register *twice* via lumina/core/Builder.h's mechanism --
// once as the section's actual body and once more as a stray direct
// child of that Column. A bare VNode has no such destructor.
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
    // Builder DSL version: a bare `Widget(...)` inside a Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runExpansionDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> expanded(false);

        // Called fresh on every render -- no persistent widget tree,
        // just plain C++ describing what the page should look like
        // right now (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // This first buildUi() call happens before the Server
                // exists (it's passed to the Server constructor below),
                // so this .onClick() registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                Expansion("advanced-expansion", "What's inside?", expanded.get())
                    .setContent(lumina::core::VNode("advanced-expansion-body", "Nothing scary -- just a few advanced settings."))
                    .onClick([&expanded](const std::string&) {
                        expanded.update([](bool value) { return !value; });
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() re-renders on expanded changing and on
        // every connection open/close, in one call (see Server.hpp);
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out in button_example.cpp.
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

        // Same wiring as runExpansionDsl() above.
        server.renderOn(buildUi, expanded);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runExpansionDsl, runExpansionExplicit);
}
