// Chip: a row of removable tags -- one State<std::vector<std::string>>
// holding the tag list, one removable Chip per tag, and a Reset button
// that restores the original three. Same shape as every example here:
// runChipDsl() and runChipExplicit() build and serve the identical app
// two ways; main() picks via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Every chip's remove button reports the same target -- "tags-row" --
// instead of its own id, via setRemoveTarget("tags-row", tag) (see
// Chip.h), so one handler covers however many tags currently exist.
//
// Chip's own .on() only registers against its own id, not a shared
// target, so it can't be used here -- this is the one widget in the
// file that needs the raw `server.events().on(targetId, eventName,
// handler)` API instead. Registered once, right after the Server is
// constructed (it needs `server`, which doesn't exist yet inside the
// first buildUi() call) -- it doesn't need to re-register on every
// render since it captures `tags` by reference.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Chip.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Button;
using lumina::widgets::Chip;

namespace {
    // The tag list every demo starts with, and what "Reset" restores it
    // to -- a plain constant rather than re-derived from `tags`, since
    // the point of Reset is to get back to a state the app may have
    // long since diverged from.
    const std::vector<std::string> kInitialTags = {"Design", "Engineering", "Growth"};

    // Builder DSL version: a bare `Widget(...)` inside a Row/Column body
    // lambda attaches itself as a child automatically -- no
    // `.addChild()` needed. See lumina/core/Builder.h (and its
    // @warning: a *named* local registers when it goes out of scope,
    // not where it's declared).
    int runChipDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> tags(kInitialTags);

        // Called fresh on every render -- no persistent widget tree,
        // just plain C++ describing what the page should look like
        // right now (see State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Row(RowProps{.id = "tags-row", .gap = 8}, [&] {
                    for (const auto& tag : tags.get()) {
                        Chip("chip-" + tag, tag, true).setRemoveTarget("tags-row", tag);
                    }
                });
                // This first buildUi() call happens before the Server
                // exists (it's passed to the Server constructor below),
                // so this .onClick() registration is a harmless no-op;
                // every later buildUi() call registers correctly.
                Button("reset-tags-btn", "Reset").onClick([&tags](const std::string&) {
                    tags.set(kInitialTags);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // See this file's top comment for why this is registered
        // directly against the Server's EventRouter, once, here --
        // rather than via a widget's own .on()/.onClick().
        server.events().on("tags-row", "click", [&tags](const std::string& value) {
            if (!value.empty()) {
                tags.update([&value](std::vector<std::string> current) {
                    std::erase(current, value);
                    return current;
                });
            }
        });

        // Server::renderOn() re-renders on tags changing and on every
        // connection open/close, in one call (see Server.hpp);
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out in button_example.cpp.
        server.renderOn(buildUi, tags);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runChipDsl() line for line.
    int runChipExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> tags(kInitialTags);

        auto buildUi = [&] {
            Row tagsRow("tags-row");
            tagsRow.style().gap = 8;
            for (const auto& tag : tags.get()) {
                Chip chip("chip-" + tag, tag, true);
                chip.setRemoveTarget("tags-row", tag);
                tagsRow.addChild(chip.build());
            }

            Button resetButton("reset-tags-btn", "Reset");
            resetButton.onClick([&tags](const std::string&) {
                tags.set(kInitialTags);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(tagsRow.build());
            root.addChild(resetButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same wiring as runChipDsl() above.
        server.events().on("tags-row", "click", [&tags](const std::string& value) {
            if (!value.empty()) {
                tags.update([&value](std::vector<std::string> current) {
                    std::erase(current, value);
                    return current;
                });
            }
        });

        server.renderOn(buildUi, tags);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runChipDsl, runChipExplicit);
}
