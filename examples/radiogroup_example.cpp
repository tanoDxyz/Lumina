// RadioGroup: a three-option, mutually-exclusive picker -- one
// State<std::string> holding the selected plan's id, a RadioGroup
// rendering all three as native radio inputs sharing one `name`, and a
// Label reflecting the selected plan's display text. Like every widget
// example: runRadioGroupDsl()/runRadioGroupExplicit() build and serve the
// same app two ways, picked by main() via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// Every radio input reports the *group's* id (not its own) as the event
// target, with its own option value as `value`, so one .onChange() covers
// however many options exist.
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

    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runRadioGroupDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<RadioGroup::Option> options = {
            {"basic", "Basic"}, {"pro", "Pro"}, {"enterprise", "Enterprise"}};
        lumina::core::State<std::string> plan("basic");

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selected", "Plan: " + labelFor(options, plan.get()));
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op.
                RadioGroup("plan-picker", options, plan.get()).onChange([&plan](const std::string& value) {
                    plan.set(value);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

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

        server.renderOn(buildUi, plan);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runRadioGroupDsl, runRadioGroupExplicit);
}
