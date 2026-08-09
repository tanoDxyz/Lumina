// ListView: a virtualized, fixed-row-height list of 200 items -- one
// State<float> holding the current scroll offset, one ListView rendering
// only whatever slice of those 200 rows is currently visible (plus a small
// overscan buffer -- see ListView.h's own class doc comment for exactly
// how the virtualization/slot-recycling works). Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runListViewDsl() and runListViewExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Two things worth calling out that button_example.cpp doesn't need to:
//
//  - ListView has no .on()/.onChange() convenience (see ListView.h --
//    unlike Button/Dialog, it exposes no on()/onClick() at all), so its
//    scroll reporting is wired the older, direct way via
//    `server.events().on("demo-list", "scroll", ...)` after the Server is
//    constructed, in both styles below. Per ListView.h's own class doc
//    comment, the browser already debounces scroll reporting client-side
//    (~80ms), so this handler fires at most every ~80ms during continuous
//    scrolling, not once per pixel -- the value arrives as a string, so
//    it's parsed with std::stof inside a try/catch that silently ignores
//    std::exception on malformed input, the same convention used
//    everywhere else in this codebase a numeric value arrives from a
//    client event.
//  - `.setItemBuilder(...)` needs a visible border set via `.style()` to
//    actually be visible against the page background -- an unstyled
//    240px scrollable region with no border or content outside the
//    visible rows is otherwise indistinguishable from empty page. Setting
//    a border alongside the fluent .setScrollOffset()/.setItemBuilder()
//    chain is why ListView is built as a named local here rather than a
//    single bare-temporary statement -- see lumina/core/Builder.h's own
//    @warning on named locals, and this file's Table sibling
//    (table_example.cpp) for the same nested-block pattern applied for a
//    different reason.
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
    // Builds one row's content -- a plain lumina::core::VNode, not a
    // widget, since it's called internally by ListView::build() (whether
    // that's triggered by an auto-registering destructor in the DSL
    // version, or explicitly in the explicit version below); see
    // dialog_example.cpp's matching comment on buildDialogContent() for
    // why a plain VNode is the safe choice for embedded content like this.
    lumina::core::VNode buildListItem(int index) {
        return lumina::core::VNode("list-item-" + std::to_string(index), "Item #" + std::to_string(index));
    }

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically. See
    // lumina/core/Builder.h for the mechanism, and its own @warning for
    // the sharp edge (a *named* local registers when it goes out of
    // scope, not at the line it's declared) that applies to the ListView
    // local below -- see this file's top comment for why it needs to be
    // named at all.
    int runListViewDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<float> scrollOffset(0.0f);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Wrapped in its own block so this named local registers
                // with the Column right here, not silently at the end of
                // the outer lambda -- see this file's top comment.
                {
                    ListView listView("demo-list", 200, 36.0f, 240.0f);
                    listView.style().border = lumina::style::Border{1.0f, lumina::style::Color::rgb(200, 200, 200)};
                    listView.setScrollOffset(scrollOffset.get());
                    listView.setItemBuilder(buildListItem);
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // ListView reports its own scroll position directly on its id --
        // see this file's top comment for why there's no .onScroll()-style
        // convenience to reach for instead.
        server.events().on("demo-list", "scroll", [&scrollOffset](const std::string& value) {
            try {
                scrollOffset.set(std::stof(value));
            } catch (const std::exception&) {
                // Malformed input from the client -- ignore rather than
                // crash, the same convention every numeric event handler
                // in this codebase follows.
            }
        });

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever scrollOffset changes, and also on every
        // connection open/close" into this one call -- equivalent to the
        // subscribe() + onConnectionsChanged() pair button_example.cpp
        // spells out by hand, which remains the from-scratch reference for
        // what this convenience does under the hood.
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

        // Identical wiring to runListViewDsl() above -- see its own
        // comments for what each of these calls is actually doing.
        server.events().on("demo-list", "scroll", [&scrollOffset](const std::string& value) {
            try {
                scrollOffset.set(std::stof(value));
            } catch (const std::exception&) {
                // Malformed input from the client -- ignore rather than
                // crash.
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
