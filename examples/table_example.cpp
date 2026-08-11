// Table: a data table driven by a State<vector<string>> of names -- one
// Button that appends a synthetic name, one that removes the last (a
// no-op on an empty list), one Table rebuilt fresh from the current list
// every render. Like every widget example:
// runTableDsl()/runTableExplicit() build and serve the same app two ways,
// picked by main() via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Table has no events of its own -- rebuilt via a loop of
// .addRow(rowId, cells) calls, each keyed by a stable "row-<index>" id so
// diffTrees can add/remove individual rows instead of replacing the whole
// body. Building rows needs a loop, so unlike a single bare-temporary
// Button statement, runTableDsl() wraps the Table local in its own nested
// `{ }` block -- a named local only registers when it goes out of scope
// (see lumina/core/Builder.h), so this forces it to register right where
// it appears.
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
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- except
    // Table's own nested block (see this file's top comment for why). See
    // lumina/core/Builder.h for the general mechanism.
    int runTableDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> people({"Alice", "Bob"});

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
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

                // Own block so this named local registers with the Column
                // right here, not silently at the end of the outer lambda.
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

        server.renderOn(buildUi, people);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTableDsl, runTableExplicit);
}
