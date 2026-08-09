// Button: a click counter -- one State<int>, one Label showing it, one
// Button that increments it. This is the widget-gallery's reference
// example; every other file in examples/ (see examples/README.md) follows
// this exact same shape: runXDsl() and runXExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Button::onClick() (see lumina/core/EventBinding.h) registers the click
// handler directly at the button's own declaration, in place of a separate
// `server.events().on("inc-btn", "click", ...)` call elsewhere in the
// file -- works identically in both styles below, whether the button is a
// bare temporary (runButtonDsl) or a named local (runButtonExplicit): it
// only cares about the button's own id, not how it's held. Its handler
// runs on the very first buildUi() call too (the one passed to Server's
// constructor, before that Server exists) -- see runButtonDsl()'s own
// comment at the Button() call site for why that's harmless.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runButtonDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count", "Count: " + std::to_string(clickCount.get()));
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
                Button("inc-btn", "Increment").onClick([&clickCount](const std::string&) {
                    clickCount.update([](int value) { return value + 1; });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Re-render every connection's tree whenever the count itself
        // changes -- this is what makes a click actually show up on
        // screen: State<int>::subscribe() fires on every .update(), and
        // each firing re-runs buildUi() and diffs/patches it out to every
        // connection via Server::renderAll() (see that method's own doc
        // comment in Server.hpp for exactly how the per-connection
        // diffing works).
        clickCount.subscribe([&](int) { server.renderAll(buildUi); });

        // Re-render once more specifically when a connection joins or
        // leaves -- without this, a browser that connects after a few
        // clicks have already happened would see whatever tree was live
        // at server startup (Count: 0) until the next click came along,
        // instead of the current count right away.
        server.onConnectionsChanged([&] { server.renderAll(buildUi); });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runButtonDsl() line for line.
    int runButtonExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> clickCount(0);

        auto buildUi = [&] {
            Label countLabel("count", "Count: " + std::to_string(clickCount.get()));
            Button incrementButton("inc-btn", "Increment");
            incrementButton.onClick([&clickCount](const std::string&) {
                clickCount.update([](int value) { return value + 1; });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(incrementButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runButtonDsl() above -- see its own comments
        // for what renderAll()/onConnectionsChanged() are actually doing.
        clickCount.subscribe([&](int) { server.renderAll(buildUi); });
        server.onConnectionsChanged([&] { server.renderAll(buildUi); });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runButtonDsl, runButtonExplicit);
}
