// Link: two static hyperlinks. Unlike every other example here, this demo
// has no State: a Link renders a real `<a href="...">` with no
// `data-lumina-event` attribute, so a click just navigates the browser
// directly and nothing round-trips to the server. Like Divider, it's
// intentionally static -- it exists to show how Link build()s, not to
// demonstrate reactivity. Still follows the same two-function/two-style
// shape: runLinkDsl()/runLinkExplicit(), picked by main() via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Link.h"

#include "support/ExampleCli.h"

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Link;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runLinkDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        // No State here, and the tree never changes -- buildUi is still a
        // plain lambda purely to stay consistent with the rest of the
        // gallery.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Link("docs-link", "Documentation", "https://example.com/docs");
                Link("about-link", "About", "https://example.com/about");
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Compare against runLinkDsl() line for line.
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
        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runLinkDsl, runLinkExplicit);
}
