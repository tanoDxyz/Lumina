// Stepper: a 4-step checkout wizard -- Back/Next buttons advance
// linearly, and clicking a Done step's circle jumps straight back to it
// (see Stepper.h's own doc comment for why only Done steps are
// clickable). One State<std::string> holds the current step id; step
// state (Done/Current/Upcoming) is derived, not stored. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runStepperDsl() and runStepperExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Stepper.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::Stepper;

namespace {
    std::vector<Stepper::Step> checkoutSteps() {
        return {{"account", "Account"}, {"shipping", "Shipping"}, {"payment", "Payment"}, {"review", "Review"}};
    }

    // Index of `stepId` within `steps`, or -1 if not found -- used below
    // to step Back/Next by one position and to clamp at either end.
    int indexOf(const std::vector<Stepper::Step>& steps, const std::string& stepId) {
        for (std::size_t i = 0; i < steps.size(); ++i) {
            if (steps[i].id == stepId) return static_cast<int>(i);
        }
        return -1;
    }

    int runStepperDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const auto steps = checkoutSteps();
        lumina::core::State<std::string> currentStepId(steps.front().id);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("step-label", "Current step: " + currentStepId.get());

                Stepper("checkout-stepper", steps, currentStepId.get())
                    .onClick([&](const std::string& stepId) { currentStepId.set(stepId); });

                Row(RowProps{.id = "controls", .gap = 8}, [&] {
                    const int index = indexOf(steps, currentStepId.get());
                    Button("back-btn", "Back").onClick([&, index](const std::string&) {
                        if (index > 0) currentStepId.set(steps[index - 1].id);
                    });
                    Button("next-btn", "Next").onClick([&, index](const std::string&) {
                        if (index >= 0 && index + 1 < static_cast<int>(steps.size())) {
                            currentStepId.set(steps[index + 1].id);
                        }
                    });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, currentStepId);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runStepperDsl() line for line.
    int runStepperExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const auto steps = checkoutSteps();
        lumina::core::State<std::string> currentStepId(steps.front().id);

        auto buildUi = [&] {
            Label stepLabel("step-label", "Current step: " + currentStepId.get());

            Stepper stepper("checkout-stepper", steps, currentStepId.get());
            stepper.onClick([&](const std::string& stepId) { currentStepId.set(stepId); });

            const int index = indexOf(steps, currentStepId.get());
            Button backButton("back-btn", "Back");
            backButton.onClick([&, index](const std::string&) {
                if (index > 0) currentStepId.set(steps[index - 1].id);
            });
            Button nextButton("next-btn", "Next");
            nextButton.onClick([&, index](const std::string&) {
                if (index >= 0 && index + 1 < static_cast<int>(steps.size())) {
                    currentStepId.set(steps[index + 1].id);
                }
            });

            Row controls("controls");
            controls.style().gap = 8;
            controls.addChild(backButton.build()).addChild(nextButton.build());

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(stepLabel.build());
            root.addChild(stepper.build());
            root.addChild(controls.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, currentStepId);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runStepperDsl, runStepperExplicit);
}
