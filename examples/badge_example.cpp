// Badge: an unread/read status pill -- one State<bool>, one Badge reflecting
// it, one Button that flips it. Same shape as button_example.cpp (see that
// file's own top comment for the general pattern every widget-gallery
// example follows): runBadgeDsl() and runBadgeExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Badge has no events of its own (see Badge.h) -- there's nothing to
// subscribe to on the widget itself, so like every other passive widget in
// this gallery it's driven from a Button's onClick() instead, exactly like
// button_example.cpp's own click handler. Unlike Avatar, Badge.cpp has no
// fallback background of its own -- an unstyled Badge is just rounded,
// padded, invisible text -- so this demo sets style().background (plus
// textColor for legibility against it) to the one thing actually needed for
// the pill to read as a pill at all; nothing beyond that. In the DSL
// version below, setting two style fields needs a named `badge` local
// (style() returns a Style&, not a Badge&, so it can't be chained off a
// bare temporary the way Button's setLabel()/onClick() can) -- wrapped in
// its own nested block per Builder.h's own guidance, so it still registers
// exactly where it appears in source order rather than at the end of the
// enclosing lambda body.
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
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runBadgeDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> unread(true);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                {
                    Badge badge("status-badge", unread.get() ? "Unread" : "Read");
                    badge.style().background = Color::rgb(37, 99, 235);
                    badge.style().textColor = Color::rgb(255, 255, 255);
                }
                // Button::onClick() registers with whatever Server is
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
                Button("toggle-badge-btn", "Toggle").onClick([&unread](const std::string&) {
                    unread.update([](bool v) { return !v; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on unread changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pair spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, unread);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runBadgeDsl() line for line.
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

        // Identical wiring to runBadgeDsl() above -- see its own comment
        // for what Server::renderOn() is actually doing.
        server.renderOn(buildUi, unread);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runBadgeDsl, runBadgeExplicit);
}
