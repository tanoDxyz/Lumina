// Badge: an unread/read status pill -- one State<bool>, one Badge
// reflecting it, one Button that flips it.
//
// runBadgeDsl() and runBadgeExplicit() build and serve the same app
// two ways; main() picks via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Badge has no events of its own, so like every other passive widget
// here it's driven from a Button's onClick(). Unlike Avatar, an
// unstyled Badge has no fallback background -- it's just rounded,
// padded, invisible text -- so this demo sets style().background and
// textColor. In the DSL version, style() returns a Style&, not a
// Badge&, so it can't chain off a bare temporary the way Button's
// setLabel()/onClick() can -- hence the named `badge` local, wrapped
// in its own block so it still registers in source order.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Badge.h"
#include "lumina/widgets/Button.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::style::Color;
using lumina::widgets::Badge;
using lumina::widgets::Button;

namespace {
    // Builder DSL: a bare `Widget(...)` statement inside a body lambda
    // attaches itself as a child automatically -- no `.addChild()`
    // call below. See lumina/core/Builder.h, and its @warning: a
    // *named* local registers when it goes out of scope, not at the
    // line it's declared.
    int runBadgeDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> unread(true);

        // Called fresh on every render -- no persistent widget tree,
        // just C++ describing the page right now (see State<T>'s doc
        // comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                {
                    Badge badge("status-badge", unread.get() ? "Unread" : "Read");
                    badge.style().background = Color::rgb(37, 99, 235);
                    badge.style().textColor = Color::rgb(255, 255, 255);
                }
                // onClick() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server exists, so
                // this .onClick() is a no-op -- harmless, since this
                // call's only job is producing the initial HTML; every
                // later buildUi() call registers correctly.
                Button("toggle-badge-btn", "Toggle").onClick([&unread](const std::string&) {
                    unread.update([](bool v) { return !v; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // renderOn() folds "re-render on unread changing, plus on every
        // connection open/close" into one call -- see
        // button_example.cpp's explicit version for what it does under
        // the hood.
        server.renderOn(buildUi, unread);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, every widget a named local attached
    // via `.addChild()`; compare against runBadgeDsl() line for line.
    int runBadgeExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> unread(true);

        auto buildUi = [&] {
            Badge statusBadge("status-badge", unread.get() ? "Unread" : "Read");
            statusBadge.style().background = Color::rgb(37, 99, 235);
            statusBadge.style().textColor = Color::rgb(255, 255, 255);

            Button toggleButton("toggle-badge-btn", "Toggle");
            toggleButton.onClick([&unread](const std::string&) {
                unread.update([](bool v) { return !v; });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusBadge.build());
            root.addChild(toggleButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runBadgeDsl() above.
        server.renderOn(buildUi, unread);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runBadgeDsl, runBadgeExplicit);
}
