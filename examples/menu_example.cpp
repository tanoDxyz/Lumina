// Menu: a click-triggered dropdown of actions -- one State<bool> for
// whether it's open, one State<std::string> for the last item chosen, a
// Menu with two items ("Save"/"Delete"), and a Label showing the last
// action. Same shape as every widget example (see button_example.cpp):
// runMenuDsl() and runMenuExplicit() build the same app two ways; main()
// picks via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Menu::onClick() (see EventBinding.h) fires for both the trigger and
// every item, distinguished by value: empty means the trigger was
// clicked (toggle `open`), non-empty is the clicked item's id (see
// Menu.h) -- so one handler covers opening/closing and picking an item.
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
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` calls below. See Builder.h, and its @warning about
    // named locals registering at scope exit, not declaration.
    int runMenuDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> menuOpen(false);
        lumina::core::State<std::string> lastAction("");

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now (see
        // State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("last-action", "Last action: " + (lastAction.get().empty() ? "none" : lastAction.get()));
                // This first buildUi() call happens before the Server below
                // exists, so .onClick() here is a no-op -- harmless, since
                // this build only produces the initial static HTML; every
                // later buildUi() call registers the handler for real.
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

        // renderOn() re-renders on menuOpen or lastAction changing, plus on
        // every connection open/close -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp.
        server.renderOn(buildUi, menuOpen, lastAction);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built the traditional way -- named
    // locals attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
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

        // Same renderOn() wiring as runMenuDsl() above.
        server.renderOn(buildUi, menuOpen, lastAction);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runMenuDsl, runMenuExplicit);
}
