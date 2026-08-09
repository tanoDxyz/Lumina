// Chip: a row of removable tags -- one State<std::vector<std::string>>
// holding the current tag list, one removable Chip per tag, and a Reset
// button that restores the original three tags. Same shape as
// button_example.cpp (see that file's own top comment for the general
// pattern every widget-gallery example follows): runChipDsl() and
// runChipExplicit() build and serve the identical app two different ways,
// and main() picks between them via `--style=dsl|explicit` (default: dsl)
// using the shared dispatcher in support/ExampleCli.h.
//
// Every chip's remove button reports the *same* target -- "tags-row" --
// instead of its own id, via setRemoveTarget("tags-row", tag) (see
// Chip.h's own doc comment on this shared-target-plus-value pattern,
// the same one RadioGroup/Tabs use), so one handler registered once
// covers however many tags currently exist rather than needing one
// handler per chip re-registered on every add/remove.
//
// Unlike Button::onClick()/Picker::onChange()/etc., Chip's own .on() only
// ever registers against *this chip's own* id (see Chip.h: "Only takes
// effect for the default (non-grouped) remove target"), so it can't be
// used here -- no chip in this demo owns the id "tags-row" to hang a
// .onClick() off of. This is the one place among this file's six widgets
// that genuinely has no built-in convenience for what's needed, so it
// falls back to `server.events().on(targetId, eventName, handler)`
// directly -- explicitly called out in EventBinding.h's own doc comment
// as "still fully supported", just requiring the target id to be spelled
// out by hand since it isn't any single widget's own id. Registered once,
// right after the Server is constructed (it needs `server` itself, which
// doesn't exist yet inside buildUi()'s first call), rather than inside
// buildUi() alongside the chips -- unlike a widget's own .on(), which
// re-registers harmlessly on every render, this only ever needs to run
// once, since the handler captures `tags` by reference and that
// reference never changes.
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
    // to -- kept as a plain constant rather than re-derived from `tags`
    // some other way, since the whole point of Reset is to get back to a
    // state the running app may have long since diverged from.
    const std::vector<std::string> kInitialTags = {"Design", "Engineering", "Growth"};

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Row/Column's body lambda, attaches itself as a child automatically --
    // no `.addChild()` call anywhere below. See lumina/core/Builder.h for
    // the mechanism, and its own @warning for the one sharp edge (a
    // *named* local registers when it goes out of scope, not at the line
    // it's declared) worth knowing before reaching for this on a bigger
    // tree.
    int runChipDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<std::string>> tags(kInitialTags);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Row(RowProps{.id = "tags-row", .gap = 8}, [&] {
                    for (const auto& tag : tags.get()) {
                        Chip("chip-" + tag, tag, true).setRemoveTarget("tags-row", tag);
                    }
                });
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onClick() call is a no-op
                // (nothing to register with yet), same as every other
                // widget's .on()/.onClick() in this file -- see
                // button_example.cpp's runButtonDsl() comment for why
                // that's harmless.
                Button("reset-tags-btn", "Reset").onClick([&tags](const std::string&) {
                    tags.set(kInitialTags);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // See this file's own top comment for why this is registered
        // directly against the Server's EventRouter, once, here -- rather
        // than via a widget's own .on()/.onClick() inside buildUi() the
        // way every other widget in this file's siblings do it.
        server.events().on("tags-row", "click", [&tags](const std::string& value) {
            if (!value.empty()) {
                tags.update([&value](std::vector<std::string> current) {
                    std::erase(current, value);
                    return current;
                });
            }
        });

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on tags changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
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

        // Identical wiring to runChipDsl() above -- see its own comments
        // for why this is registered directly against the Server's
        // EventRouter rather than through a widget's own .on()/.onClick().
        server.events().on("tags-row", "click", [&tags](const std::string& value) {
            if (!value.empty()) {
                tags.update([&value](std::vector<std::string> current) {
                    std::erase(current, value);
                    return current;
                });
            }
        });

        // Identical wiring to runChipDsl() above -- see its own comment
        // for what renderOn() is actually doing.
        server.renderOn(buildUi, tags);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runChipDsl, runChipExplicit);
}
