// Dialog: a modal opened by a button and closed by its own built-in close
// control -- one State<bool> tracking whether it's open, one Button that
// opens it, one Dialog conditionally present in the tree. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runDialogDsl() and runDialogExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// The one thing worth calling out that button_example.cpp doesn't need to:
// per Dialog.h's own class doc comment, a *closed* Dialog isn't rendered as
// a hidden placeholder -- it simply isn't added to the tree at all. Both
// functions below therefore only construct/add the Dialog inside an
// `if (dialogOpen.get())` around the Dialog statement itself, in both the
// DSL and explicit forms. Dialog::onClick() (see lumina/core/EventBinding.h,
// the same convenience Button has) is wired to the dialog's *own* id --
// per Dialog.h's doc comment, the dialog's built-in close button reports a
// click on that same id, not a separate id of its own -- which is what
// lets closing it just be another .onClick() handler, no separate
// server.events().on("info-dialog-close", ...) needed anywhere.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/core/VNode.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Dialog.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Dialog;

namespace {
    // A short, static piece of content for the dialog's body -- a plain
    // lumina::core::VNode, not another widget. Building it from a widget
    // instead (e.g. a bare `Label(...)`) would be its own trap here:
    // per lumina/core/Builder.h, a widget's own auto-registering
    // destructor fires wherever it goes out of scope, and setContent()
    // below is called from *inside* the Column's active builder scope in
    // runDialogDsl() -- a nested Label temporary would therefore also
    // self-register as an extra, unwrapped sibling of the dialog, not
    // just become its content. A plain VNode has no such destructor, so
    // it's the safe building block for embedded static content in either
    // style below.
    lumina::core::VNode buildDialogContent() {
        return lumina::core::VNode(
            "info-dialog-body", "Lumina is a server-authoritative reactive UI framework.");
    }

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runDialogDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> dialogOpen(false);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onClick() call is a no-op. See
                // button_example.cpp's own comment at its Button() call
                // site for the full explanation of why that's harmless.
                Button("open-dialog-btn", "Show Info").onClick([&dialogOpen](const std::string&) {
                    dialogOpen.set(true);
                });
                // Only present in the tree while open -- see this file's
                // top comment and Dialog.h's own doc comment for why.
                if (dialogOpen.get()) {
                    Dialog("info-dialog", "About")
                        .setContent(buildDialogContent())
                        .onClick([&dialogOpen](const std::string&) { dialogOpen.set(false); });
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever dialogOpen changes, and also on every
        // connection open/close" into this one call -- equivalent to the
        // subscribe() + onConnectionsChanged() pair button_example.cpp
        // spells out by hand, which remains the from-scratch reference for
        // what this convenience does under the hood.
        server.renderOn(buildUi, dialogOpen);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runDialogDsl() line for line.
    int runDialogExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> dialogOpen(false);

        auto buildUi = [&] {
            Button openButton("open-dialog-btn", "Show Info");
            openButton.onClick([&dialogOpen](const std::string&) { dialogOpen.set(true); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(openButton.build());

            // Same "don't add it at all while closed" rule as the DSL
            // version above.
            if (dialogOpen.get()) {
                Dialog infoDialog("info-dialog", "About");
                infoDialog.setContent(buildDialogContent());
                infoDialog.onClick([&dialogOpen](const std::string&) { dialogOpen.set(false); });
                root.addChild(infoDialog.build());
            }

            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runDialogDsl() above -- see its own comment,
        // and button_example.cpp's from-scratch version, for what this
        // renderOn() call is actually doing.
        server.renderOn(buildUi, dialogOpen);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runDialogDsl, runDialogExplicit);
}
