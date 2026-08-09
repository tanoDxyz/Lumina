// RadioGroup: a three-option, mutually-exclusive picker -- one
// State<std::string> holding the currently selected plan's id, a
// RadioGroup rendering all three as native radio inputs sharing one
// `name`, and a Label reflecting the selected plan's display text. Same
// shape as button_example.cpp (see that file's own top comment for the
// general pattern every widget-gallery example follows): runRadioGroupDsl()
// and runRadioGroupExplicit() build and serve the identical app two
// different ways, and main() picks between them via `--style=dsl|explicit`
// (default: dsl) using the shared dispatcher in support/ExampleCli.h.
//
// RadioGroup::onChange() (see lumina/core/EventBinding.h) registers the
// change handler directly at the group's own declaration, in place of a
// separate `server.events().on("plan-picker", "change", ...)` call
// elsewhere in the file -- works identically in both styles below. Every
// radio input in the group reports the *group's* id (not its own) as the
// event target, with its own option value as `value` (see RadioGroup.h's
// own doc comment on this shared-target pattern), so one .onChange() here
// covers however many options exist.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/RadioGroup.h"

#include "support/ExampleCli.h"

#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::RadioGroup;

namespace {
    // Maps a selected plan's id back to its display text, for the Label
    // below -- falls back to `value` itself if somehow unmatched
    // (shouldn't happen here, since plan.set() is only ever called with
    // one of RadioGroup's own option ids, but a Label showing a raw id
    // instead of crashing is a more graceful failure than either).
    std::string labelFor(const std::vector<RadioGroup::Option>& options, const std::string& value) {
        for (const auto& option : options) {
            if (option.first == value) {
                return option.second;
            }
        }
        return value;
    }

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runRadioGroupDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<RadioGroup::Option> options = {
            {"basic", "Basic"}, {"pro", "Pro"}, {"enterprise", "Enterprise"}};
        lumina::core::State<std::string> plan("basic");

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selected", "Plan: " + labelFor(options, plan.get()));
                // RadioGroup::onChange() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onChange() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real selection could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                RadioGroup("plan-picker", options, plan.get()).onChange([&plan](const std::string& value) {
                    plan.set(value);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on plan changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, plan);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runRadioGroupDsl() line for line.
    int runRadioGroupExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<RadioGroup::Option> options = {
            {"basic", "Basic"}, {"pro", "Pro"}, {"enterprise", "Enterprise"}};
        lumina::core::State<std::string> plan("basic");

        auto buildUi = [&] {
            Label selectedLabel("selected", "Plan: " + labelFor(options, plan.get()));
            RadioGroup planPicker("plan-picker", options, plan.get());
            planPicker.onChange([&plan](const std::string& value) {
                plan.set(value);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(selectedLabel.build());
            root.addChild(planPicker.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runRadioGroupDsl() above -- see its own
        // comment for what renderOn() is actually doing.
        server.renderOn(buildUi, plan);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runRadioGroupDsl, runRadioGroupExplicit);
}
