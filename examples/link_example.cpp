// Link: two static hyperlinks. Unlike every other file in this gallery (see
// button_example.cpp's own top comment for the general two-function/two-
// style pattern all of them follow), this demo has no State. Link.h is
// explicit that a Link renders a real `<a href="...">` with no
// `data-lumina-event` attribute at all -- a click just navigates the
// browser directly, the same as any ordinary web page, and nothing round-
// trips back to the server for it to react to. So, like Divider, this demo
// is intentionally static: it exists to show how Link looks and build()s,
// not to demonstrate reactivity. runLinkDsl() and runLinkExplicit() still
// build and serve the identical app two different ways, and main() picks
// between them via `--style=dsl|explicit` (default: dsl) using the shared
// dispatcher in support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Link.h"

#include "support/ExampleCli.h"

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Link;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runLinkDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        // Called once to produce the page's HTML -- there's no State here
        // and the tree never changes after construction, so unlike every
        // other example in this gallery there's nothing to re-render on;
        // buildUi still exists as a plain lambda purely so both
        // constructing the Server below and reusing the exact same tree-
        // building code stay consistent with the rest of the gallery.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Link("docs-link", "Documentation", "https://example.com/docs");
                Link("about-link", "About", "https://example.com/about");
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // No State here -- the tree never changes after construction, so
        // there's nothing to re-render on. Still need the Server actually
        // running to serve the page at all.
        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree; compare
    // against runLinkDsl() line for line.
    int runLinkExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        auto buildUi = [&] {
            Link docsLink("docs-link", "Documentation", "https://example.com/docs");
            Link aboutLink("about-link", "About", "https://example.com/about");

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(docsLink.build());
            root.addChild(aboutLink.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // No State here -- the tree never changes after construction, so
        // there's nothing to re-render on. Still need the Server actually
        // running to serve the page at all.
        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runLinkDsl, runLinkExplicit);
}
