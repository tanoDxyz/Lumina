// Dialog: a modal opened by a button and closed by its own built-in close
// control -- one State<bool> tracking whether it's open, one Button that
// opens it, one Dialog conditionally present in the tree. Same shape as
// every example here: runDialogDsl() and runDialogExplicit() build and
// serve the identical app two ways; main() picks via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Worth calling out: per Dialog.h, a *closed* Dialog isn't rendered as a
// hidden placeholder -- it simply isn't added to the tree at all. Both
// functions below only construct/add the Dialog inside an
// `if (dialogOpen.get())`. Dialog::onClick() is wired to the dialog's
// *own* id -- per Dialog.h, the built-in close button reports a click on
// that same id -- so closing it is just another .onClick() handler, no
// separate server.events().on("info-dialog-close", ...) needed.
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
    // lumina::core::VNode, not another widget. A widget (e.g. a bare
    // `Label(...)`) would self-register as an extra sibling here: per
    // lumina/core/Builder.h, its destructor fires wherever it goes out
    // of scope, and setContent() below is called from inside the
    // Column's active builder scope in runDialogDsl(). A plain VNode has
    // no such destructor, so it's the safe choice in either style.
    lumina::core::VNode buildDialogContent() {
        return lumina::core::VNode(
            "info-dialog-body", "Lumina is a server-authoritative reactive UI framework.");
    }

    // Builder DSL version: a bare `Widget(...)` inside a Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runDialogDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<bool> dialogOpen(false);

        // Called fresh on every render -- no persistent widget tree,
        // just plain C++ describing what the page should look like
        // right now (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // This first buildUi() call happens before the Server
                // exists (it's passed to the Server constructor below),
                // so this .onClick() registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                Button("open-dialog-btn", "Show Info").onClick([&dialogOpen](const std::string&) {
                    dialogOpen.set(true);
                });
                // Only present in the tree while open -- see this
                // file's top comment and Dialog.h.
                if (dialogOpen.get()) {
                    Dialog("info-dialog", "About")
                        .setContent(buildDialogContent())
                        .onClick([&dialogOpen](const std::string&) { dialogOpen.set(false); });
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() re-renders on dialogOpen changing and on
        // every connection open/close, in one call (see Server.hpp);
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out in button_example.cpp.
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

        // Same wiring as runDialogDsl() above.
        server.renderOn(buildUi, dialogOpen);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runDialogDsl, runDialogExplicit);
}
