// Switch: a notifications toggle -- one State<bool>, a Label reflecting
// it, a Switch that flips it. Like every widget example:
// runSwitchDsl()/runSwitchExplicit() build and serve the same app two
// ways, picked by main() via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Switch::onChange() (see lumina/core/EventBinding.h) registers at the
// widget's own declaration. A Switch is backed by the same
// <input type="checkbox"> as Checkbox and reports "true"/"false", hence
// the literal-string comparison rather than a numeric parse.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Switch.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Switch;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` call below. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope, not
    // where it's declared).
    int runSwitchDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> notificationsOn(true);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page should look like right now
        // (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("switch-status", notificationsOn.get() ? "Notifications: On" : "Notifications: Off");
                // Switch::onChange() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server below exists,
                // so this .onChange() is a harmless no-op -- it only
                // produces the initial HTML. Every later buildUi() call
                // registers the handler for real.
                Switch("notifications-switch", "Notifications", notificationsOn.get())
                    .onChange([&notificationsOn](const std::string& value) {
                        notificationsOn.set(value == "true");
                    });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see Server.hpp) folds "re-render on
        // notificationsOn change, and on every connection open/close"
        // into one call -- see button_example.cpp for the equivalent
        // spelled out by hand.
        server.renderOn(buildUi, notificationsOn);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built by hand -- each widget a named
    // local attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
    int runSwitchExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> notificationsOn(true);

        auto buildUi = [&] {
            Label statusLabel("switch-status", notificationsOn.get() ? "Notifications: On" : "Notifications: Off");
            Switch notificationsSwitch("notifications-switch", "Notifications", notificationsOn.get());
            notificationsSwitch.onChange([&notificationsOn](const std::string& value) {
                notificationsOn.set(value == "true");
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(notificationsSwitch.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same wiring as runSwitchDsl() above.
        server.renderOn(buildUi, notificationsOn);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSwitchDsl, runSwitchExplicit);
}
