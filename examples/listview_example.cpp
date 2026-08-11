// ListView: a virtualized, fixed-row-height list of 200 items -- one
// State<float> holding the scroll offset, one ListView rendering only the
// visible slice (plus overscan -- see ListView.h). Like every widget
// example: runListViewDsl()/runListViewExplicit() build and serve the same
// app two ways, picked by main() via `--style=dsl|explicit` (default:
// dsl) through support/ExampleCli.h.
//
// Two things worth calling out:
//  - ListView has no .onChange()-style convenience, so its scroll
//    reporting is wired the older, direct way via
//    `server.events().on("demo-list", "scroll", ...)`. The browser
//    debounces scroll reports client-side (~80ms), and the value is
//    parsed with std::stof inside a try/catch that ignores malformed
//    input.
//  - ListView needs a visible border via `.style()` -- otherwise an
//    unstyled scrollable region is indistinguishable from an empty page.
//    That's why it's a named local here (a fluent chain plus a `.style()`
//    call), not a bare-temporary statement.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/core/VNode.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"
#include "lumina/widgets/ListView.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::ListView;

namespace {
    // Builds one row's content -- a plain VNode, not a widget, since
    // ListView::build() calls it internally.
    lumina::core::VNode buildListItem(int index) {
        return lumina::core::VNode("list-item-" + std::to_string(index), "Item #" + std::to_string(index));
    }

    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically. See
    // lumina/core/Builder.h for the mechanism.
    int runListViewDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<float> scrollOffset(0.0f);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Own block so this named local registers with the Column
                // right here, not silently at the end of the outer lambda.
                {
                    ListView listView("demo-list", 200, 36.0f, 240.0f);
                    listView.style().border = lumina::style::Border{1.0f, lumina::style::Color::rgb(200, 200, 200)};
                    listView.setScrollOffset(scrollOffset.get());
                    listView.setItemBuilder(buildListItem);
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.events().on("demo-list", "scroll", [&scrollOffset](const std::string& value) {
            try {
                scrollOffset.set(std::stof(value));
            } catch (const std::exception&) {
                // Malformed input from the client -- ignore rather than crash.
            }
        });

        server.renderOn(buildUi, scrollOffset);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runListViewDsl() line for line.
    int runListViewExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<float> scrollOffset(0.0f);

        auto buildUi = [&] {
            ListView demoList("demo-list", 200, 36.0f, 240.0f);
            demoList.style().border = lumina::style::Border{1.0f, lumina::style::Color::rgb(200, 200, 200)};
            demoList.setScrollOffset(scrollOffset.get());
            demoList.setItemBuilder(buildListItem);

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(demoList.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.events().on("demo-list", "scroll", [&scrollOffset](const std::string& value) {
            try {
                scrollOffset.set(std::stof(value));
            } catch (const std::exception&) {
                // Malformed input from the client -- ignore rather than crash.
            }
        });
        server.renderOn(buildUi, scrollOffset);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runListViewDsl, runListViewExplicit);
}
