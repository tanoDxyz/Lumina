// Menu: a click-triggered dropdown of actions -- one State<bool> holding
// whether the dropdown is open, one State<std::string> holding the last
// item chosen, a Menu with two items ("Save"/"Delete"), and a Label
// reflecting the last action taken. Same shape as button_example.cpp (see
// that file's own top comment for the general pattern every widget-gallery
// example follows): runMenuDsl() and runMenuExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Menu::onClick() (see lumina/core/EventBinding.h) registers the click
// handler directly at the menu's own declaration, in place of a separate
// `server.events().on("actions-menu", "click", ...)` call elsewhere in the
// file -- works identically in both styles below. Both the trigger button
// and every item report a click on the *menu's* own id, distinguished only
// by whether a value came along (see Menu.h's own doc comment): an empty
// value means the trigger itself was clicked (toggle `open`), a non-empty
// value is the clicked item's id -- so one .onClick() here handles both
// opening/closing the dropdown and acting on whichever item was chosen.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Menu.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Menu;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runMenuDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> menuOpen(false);
        lumina::core::State<std::string> lastAction("");

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("last-action", "Last action: " + (lastAction.get().empty() ? "none" : lastAction.get()));
                // Menu::onClick() registers with whatever Server is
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
                Menu("actions-menu", "Actions", menuOpen.get())
                    .addItem("save", "Save")
                    .addItem("delete", "Delete")
                    .onClick([&menuOpen, &lastAction](const std::string& value) {
                        if (value.empty()) {
                            menuOpen.update([](bool current) { return !current; });
                        } else {
                            lastAction.set(value);
                            menuOpen.set(false);
                        }
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on menuOpen or lastAction changing, and also on every
        // connection open/close" into one call -- equivalent to the
        // explicit subscribe()+onConnectionsChanged() pattern (one
        // subscribe() per State<T>, since State<T>::subscribe() only ever
        // fires for the particular State it was registered on) spelled out
        // by hand in button_example.cpp (examples/button_example.cpp),
        // which remains the from-scratch reference for what this
        // convenience actually does under the hood.
        server.renderOn(buildUi, menuOpen, lastAction);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runMenuDsl() line for line.
    int runMenuExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> menuOpen(false);
        lumina::core::State<std::string> lastAction("");

        auto buildUi = [&] {
            Label lastActionLabel(
                "last-action", "Last action: " + (lastAction.get().empty() ? "none" : lastAction.get()));

            Menu actionsMenu("actions-menu", "Actions", menuOpen.get());
            actionsMenu.addItem("save", "Save");
            actionsMenu.addItem("delete", "Delete");
            actionsMenu.onClick([&menuOpen, &lastAction](const std::string& value) {
                if (value.empty()) {
                    menuOpen.update([](bool current) { return !current; });
                } else {
                    lastAction.set(value);
                    menuOpen.set(false);
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(lastActionLabel.build());
            root.addChild(actionsMenu.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runMenuDsl() above -- see its own comment
        // for what renderOn() is actually doing.
        server.renderOn(buildUi, menuOpen, lastAction);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runMenuDsl, runMenuExplicit);
}
