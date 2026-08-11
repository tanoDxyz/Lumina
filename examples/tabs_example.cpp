// Tabs: a two-tab strip -- one State<std::string> holding the active
// tab's id, a Tabs widget with two registered tabs ("Overview" and
// "Details"), and only the active tab's content ever sent to the client.
// Like every widget example: runTabsDsl()/runTabsExplicit() build and
// serve the same app two ways, picked by main() via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// Every tab header reports the *strip's* id (not its own) as the event
// target, with its own tabId as `value` -- one .onClick() covers however
// many tabs exist, and an empty value is ignored rather than clearing the
// active tab.
//
// Tab content is a plain VNode, not a Label widget: a Label's destructor
// auto-registers with whatever builder-body parent is active, which would
// register it *twice* here -- once as the tab's content (passed
// explicitly to addTab), once more as a stray child of the enclosing
// Column. A bare VNode has no such destructor.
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
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runTabsDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> activeTab("tab1");

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op.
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

        server.renderOn(buildUi, activeTab);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Compare against runTabsDsl() line for line.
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

        server.renderOn(buildUi, activeTab);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTabsDsl, runTabsExplicit);
}
