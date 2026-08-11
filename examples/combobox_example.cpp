// Combobox: an editable text field paired with a click-to-open dropdown
// of fixed options -- one State<PlanState> (the field's committed value,
// plus whether the dropdown is open), one Combobox, one Label echoing
// the current value. Deliberately NOT Autocomplete (see Combobox.h): the
// dropdown shows every option, unfiltered, toggled by a click on the
// chevron -- typing in the field never touches it. Same shape as every
// example here: runComboboxDsl() and runComboboxExplicit() build and
// serve the identical app two ways; main() picks via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Click the chevron to see every plan, pick one, or just type your own
// value directly into the field and click away.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Combobox.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>
#include <utility>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Combobox;
using lumina::widgets::Label;

namespace {
    std::vector<std::string> plans() {
        return {"Basic", "Pro", "Enterprise"};
    }

    struct PlanState {
        std::string value = "Basic";
        bool open = false;
    };

    // Both the trigger and every option report through this one handler
    // -- EventRouter only ever holds one handler per (target, event)
    // pair, which is why there's no separate onToggle()/onSelect().
    void handleMenuClick(lumina::core::State<PlanState>& planState, const std::string& value) {
        planState.update([&value](PlanState current) {
            if (value.empty()) {
                current.open = !current.open;
            } else {
                current.value = value;
                current.open = false;
            }
            return current;
        });
    }

    int runComboboxDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<PlanState> planState(PlanState{});

        auto buildUi = [&] {
            const PlanState& s = planState.get();
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("plan-label", "Plan: " + s.value);

                Combobox("plan-box", plans(), s.value, s.open, "Choose a plan...")
                    .onChange([&planState](const std::string& value) {
                        planState.update([&value](PlanState current) {
                            current.value = value;
                            return current;
                        });
                    })
                    .onMenuClick([&planState](const std::string& value) { handleMenuClick(planState, value); });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, planState);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runComboboxDsl() line for line.
    int runComboboxExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<PlanState> planState(PlanState{});

        auto buildUi = [&] {
            const PlanState& s = planState.get();

            Label planLabel("plan-label", "Plan: " + s.value);

            Combobox box("plan-box", plans(), s.value, s.open, "Choose a plan...");
            box.onChange([&planState](const std::string& value) {
                planState.update([&value](PlanState current) {
                    current.value = value;
                    return current;
                });
            });
            box.onMenuClick([&planState](const std::string& value) { handleMenuClick(planState, value); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(planLabel.build());
            root.addChild(box.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, planState);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runComboboxDsl, runComboboxExplicit);
}
