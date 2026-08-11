// Alert: a persistent, in-document-flow contextual message with a
// severity level -- one State<bool> for visibility, one Alert, one
// Button to bring it back after dismissing it. Deliberately not
// NotificationCenter -- see Alert.h's own top comment for the
// persistent+inline vs. transient+overlay distinction.
//
// runAlertDsl() and runAlertExplicit() build and serve the same app
// two ways; main() picks via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Click the alert's own "x" to dismiss it, then "Show alert again" to
// bring it back.
//
// The Alert is declared *last*, after the Button -- not the order it
// visually reads on screen, deliberately. A removed child that's
// re-added comes back via AddChildOp, which always appends to the end
// of its parent's DOM children rather than its logical position.
// Declaring the Alert last means "the end" is already where it
// belongs, so a dismiss-then-reshow cycle never reorders a sibling.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Alert.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>
#include <utility>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Alert;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    int runAlertDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> visible(true);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("status-label", visible.get() ? "Alert is showing" : "Alert dismissed");

                Button("reset-btn", "Show alert again").onClick([&visible](const std::string&) {
                    visible.set(true);
                });

                if (visible.get()) {
                    Alert("form-alert", "3 unsaved changes will be lost if you navigate away.",
                          Alert::Level::Warn, true)
                        .onDismiss([&visible](const std::string&) { visible.set(false); });
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, visible);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built by hand; compare against
    // runAlertDsl() line for line.
    int runAlertExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> visible(true);

        auto buildUi = [&] {
            Label statusLabel("status-label", visible.get() ? "Alert is showing" : "Alert dismissed");

            Alert alert("form-alert", "3 unsaved changes will be lost if you navigate away.", Alert::Level::Warn,
                        true);
            alert.onDismiss([&visible](const std::string&) { visible.set(false); });

            Button resetButton("reset-btn", "Show alert again");
            resetButton.onClick([&visible](const std::string&) { visible.set(true); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(resetButton.build());
            if (visible.get()) {
                root.addChild(alert.build());
            }
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, visible);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runAlertDsl, runAlertExplicit);
}
