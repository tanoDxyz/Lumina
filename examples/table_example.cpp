// Table: a data table driven by a State<vector<string>> of names -- one
// Button that appends a synthetic name, one Button that removes the last
// one (a no-op, not an error, on an empty list), one Table rebuilt fresh
// from the current list on every render. Same shape as button_example.cpp's
// own top comment describes for every widget-gallery example:
// runTableDsl() and runTableExplicit() build and serve the identical app
// two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Table itself (see lumina/widgets/Table.h) reports no events of its own --
// like ProgressBar/Label, it's a pure display widget, rebuilt from
// `people.get()` on every render via a loop of .addRow(rowId, cells)
// calls, each keyed by a stable "row-<index>" id so lumina::core::diffTrees
// can add/remove individual rows instead of replacing the whole table body.
// Building rows needs a *loop*, which is the one case in this file where
// the builder-DSL version can't just chain a single bare-temporary
// statement the way button_example.cpp's Button does: per
// lumina/core/Builder.h's own @warning, a *named* local only registers
// when it goes out of scope, so runTableDsl() below wraps the Table local
// in its own nested `{ }` block, forcing it to register at exactly the
// point it appears in the Column's body rather than silently at the end
// of the whole lambda.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Table.h"

#include "support/ExampleCli.h"

#include <cstddef>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Table;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below, except for Table's own nested
    // block (see this file's top comment for why that one needs it). See
    // lumina/core/Builder.h for the general mechanism.
    int runTableDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> people({"Alice", "Bob"});

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens before that Server exists,
                // so this first .onClick() call is a no-op; see
                // button_example.cpp's own comment at its Button() call
                // site for the full explanation of why that's harmless.
                Button("add-person-btn", "Add").onClick([&people](const std::string&) {
                    people.update([](std::vector<std::string> current) {
                        current.push_back("Person " + std::to_string(current.size() + 1));
                        return current;
                    });
                });
                Button("remove-person-btn", "Remove").onClick([&people](const std::string&) {
                    people.update([](std::vector<std::string> current) {
                        if (!current.empty()) current.pop_back();
                        return current;
                    });
                });

                // See this file's top comment: a named local, wrapped in
                // its own block so it registers with the Column right
                // here, not silently at the end of the outer lambda.
                {
                    Table table("people-table", {"#", "Name"});
                    const std::vector<std::string> current = people.get();
                    for (std::size_t i = 0; i < current.size(); ++i) {
                        table.addRow("row-" + std::to_string(i), {std::to_string(i), current[i]});
                    }
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever people changes, and also on every connection
        // open/close" into this one call -- equivalent to the subscribe()
        // + onConnectionsChanged() pair button_example.cpp spells out by
        // hand, which remains the from-scratch reference for what this
        // convenience does under the hood.
        server.renderOn(buildUi, people);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runTableDsl() line for line.
    int runTableExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> people({"Alice", "Bob"});

        auto buildUi = [&] {
            Button addButton("add-person-btn", "Add");
            addButton.onClick([&people](const std::string&) {
                people.update([](std::vector<std::string> current) {
                    current.push_back("Person " + std::to_string(current.size() + 1));
                    return current;
                });
            });
            Button removeButton("remove-person-btn", "Remove");
            removeButton.onClick([&people](const std::string&) {
                people.update([](std::vector<std::string> current) {
                    if (!current.empty()) current.pop_back();
                    return current;
                });
            });

            Table peopleTable("people-table", {"#", "Name"});
            const std::vector<std::string> current = people.get();
            for (std::size_t i = 0; i < current.size(); ++i) {
                peopleTable.addRow("row-" + std::to_string(i), {std::to_string(i), current[i]});
            }

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(addButton.build());
            root.addChild(removeButton.build());
            root.addChild(peopleTable.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runTableDsl() above -- see its own comment,
        // and button_example.cpp's from-scratch version, for what this
        // renderOn() call is actually doing.
        server.renderOn(buildUi, people);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTableDsl, runTableExplicit);
}
