// Tabs: a two-tab strip -- one State<std::string> holding the active
// tab's id, a Tabs widget with two registered tabs ("Overview" and
// "Details"), and only the active tab's static content ever sent to the
// client. Same shape as button_example.cpp (see that file's own top
// comment for the general pattern every widget-gallery example follows):
// runTabsDsl() and runTabsExplicit() build and serve the identical app two
// different ways, and main() picks between them via `--style=dsl|explicit`
// (default: dsl) using the shared dispatcher in support/ExampleCli.h.
//
// Tabs::onClick() (see lumina/core/EventBinding.h) registers the click
// handler directly at the tab strip's own declaration, in place of a
// separate `server.events().on("info-tabs", "click", ...)` call elsewhere
// in the file -- works identically in both styles below. Every tab header
// reports the *strip's* id (not its own) as the event target, with its own
// tabId as `value` (see Tabs.h's own doc comment on this shared-target
// pattern, the same one RadioGroup uses) -- so one .onClick() here covers
// however many tabs exist, and an empty value (this codebase's convention
// for "nothing to do") is simply ignored rather than clearing the active
// tab.
//
// Tab content is built as a plain lumina::core::VNode rather than a Label
// widget: a Label's destructor auto-registers its own build() output with
// whatever builder-body parent is currently active (see
// lumina/core/Builder.h) -- harmless as a bare Column/Row child, but
// wrong here, since a Label constructed as a nested temporary inside
// Tabs(...).addTab(...), itself written inside runTabsDsl()'s Column
// body, would register *twice*: once as the tab's actual content (passed
// explicitly to addTab) and once more, unwanted, as a stray direct child
// of that Column. A bare VNode has no such destructor, so it only ever
// ends up where it's explicitly placed.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/core/VNode.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Tabs.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Tabs;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runTabsDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> activeTab("tab1");

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Tabs::onClick() registers with whatever Server is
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
                Tabs("info-tabs", activeTab.get())
                    .addTab("tab1", "Overview",
                        lumina::core::VNode("tab1-content", "This is the overview panel."))
                    .addTab("tab2", "Details",
                        lumina::core::VNode("tab2-content", "This is the details panel."))
                    .onClick([&activeTab](const std::string& value) {
                        if (!value.empty()) {
                            activeTab.set(value);
                        }
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on activeTab changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, activeTab);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runTabsDsl() line for line.
    int runTabsExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> activeTab("tab1");

        auto buildUi = [&] {
            Tabs infoTabs("info-tabs", activeTab.get());
            infoTabs.addTab("tab1", "Overview", lumina::core::VNode("tab1-content", "This is the overview panel."));
            infoTabs.addTab("tab2", "Details", lumina::core::VNode("tab2-content", "This is the details panel."));
            infoTabs.onClick([&activeTab](const std::string& value) {
                if (!value.empty()) {
                    activeTab.set(value);
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(infoTabs.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runTabsDsl() above -- see its own comment
        // for what renderOn() is actually doing.
        server.renderOn(buildUi, activeTab);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTabsDsl, runTabsExplicit);
}
