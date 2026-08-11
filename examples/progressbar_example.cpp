// ProgressBar: a determinate progress fill -- one State<double> holding a
// 0.0-1.0 fraction, two Buttons that nudge it by 10 points, one Label
// showing the percentage, one ProgressBar showing the fill. Like every
// widget example: runProgressBarDsl()/runProgressBarExplicit() build and
// serve the same app two ways, picked by main() via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// ProgressBar has no events of its own -- a pure display widget, rebuilt
// from `progress.get()` each render. `std::clamp` keeps the value in
// [0, 1]; ProgressBar::build() also clamps the rendered fill width on its
// own, but clamping the State itself keeps the percentage Label in range
// too.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/ProgressBar.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::ProgressBar;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runProgressBarDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> progress(0.3);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("progress-label",
                      "Progress: " + std::to_string(static_cast<int>(progress.get() * 100)) + "%");
                ProgressBar("demo-progress", progress.get());
                Button("increase-btn", "+10%").onClick([&progress](const std::string&) {
                    progress.update([](double p) { return std::clamp(p + 0.1, 0.0, 1.0); });
                });
                Button("decrease-btn", "-10%").onClick([&progress](const std::string&) {
                    progress.update([](double p) { return std::clamp(p - 0.1, 0.0, 1.0); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, progress);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runProgressBarDsl() line for line.
    int runProgressBarExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> progress(0.3);

        auto buildUi = [&] {
            Label progressLabel(
                "progress-label", "Progress: " + std::to_string(static_cast<int>(progress.get() * 100)) + "%");
            ProgressBar demoProgress("demo-progress", progress.get());

            Button increaseButton("increase-btn", "+10%");
            increaseButton.onClick([&progress](const std::string&) {
                progress.update([](double p) { return std::clamp(p + 0.1, 0.0, 1.0); });
            });
            Button decreaseButton("decrease-btn", "-10%");
            decreaseButton.onClick([&progress](const std::string&) {
                progress.update([](double p) { return std::clamp(p - 0.1, 0.0, 1.0); });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(progressLabel.build());
            root.addChild(demoProgress.build());
            root.addChild(increaseButton.build());
            root.addChild(decreaseButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, progress);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runProgressBarDsl, runProgressBarExplicit);
}
