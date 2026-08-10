// Timeline: a deploy-activity feed that grows one click at a time -- one
// State<std::vector<Timeline::Entry>> holding every entry so far, and an
// "Add deploy event" button that appends a synthetic one. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runTimelineDsl() and runTimelineExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Timeline itself holds no state of its own (unlike LiveChart/LogPanel --
// see either's own doc comment for that different shape): it's rebuilt
// fresh from `entries` every render, same as every other widget in this
// file. What makes an appended entry still cheap (see Timeline.h's own
// top comment) is that each entry's id stays stable across renders, so
// the diff engine recognizes "everything but the new last entry is
// unchanged" regardless of the Timeline object itself being freshly
// constructed each time.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Timeline.h"

#include "support/ExampleCli.h"

#include <cstdint>
#include <format>
#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::Timeline;

namespace {
    struct SyntheticDeploy {
        const char* service;
        const char* version;
    };

    // A small fixed pool, cycled deterministically by count -- same
    // "believable, not statistically real" stance live_chart_example.cpp's
    // own syntheticSample() takes, for the same reason (a reproducible
    // demo, not statistical realism).
    const SyntheticDeploy& deployFor(std::uint64_t count) {
        static const SyntheticDeploy pool[] = {
            {"api", "2.3.0"}, {"web", "1.14.2"}, {"worker", "0.9.1"}, {"api", "2.3.1"}, {"web", "1.15.0"},
        };
        constexpr std::size_t poolSize = sizeof(pool) / sizeof(pool[0]);
        return pool[count % poolSize];
    }

    int runTimelineDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<Timeline::Entry>> entries(std::vector<Timeline::Entry>{
            {.id = "e0", .title = "api deployed 2.2.0", .timestamp = "3 days ago", .description = "Initial rollout"},
        });
        lumina::core::State<std::uint64_t> deployCount(1);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("count-label", std::format("{} events", entries.get().size()));

                Button("add-deploy-btn", "Add Deploy Event").onClick([&](const std::string&) {
                    const auto count = deployCount.get();
                    const auto& deploy = deployFor(count);
                    entries.update([&](std::vector<Timeline::Entry> current) {
                        current.push_back(Timeline::Entry{
                            .id = std::format("e{}", count),
                            .title = std::format("{} deployed {}", deploy.service, deploy.version),
                            .timestamp = "just now",
                            .description = "",
                        });
                        return current;
                    });
                    deployCount.update([](std::uint64_t n) { return n + 1; });
                });

                {
                    Timeline timeline("deploy-timeline");
                    for (const auto& entry : entries.get()) {
                        timeline.addEntry(entry);
                    }
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, entries, deployCount);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runTimelineDsl() line for line.
    int runTimelineExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::vector<Timeline::Entry>> entries(std::vector<Timeline::Entry>{
            {.id = "e0", .title = "api deployed 2.2.0", .timestamp = "3 days ago", .description = "Initial rollout"},
        });
        lumina::core::State<std::uint64_t> deployCount(1);

        auto buildUi = [&] {
            Label countLabel("count-label", std::format("{} events", entries.get().size()));

            Button addButton("add-deploy-btn", "Add Deploy Event");
            addButton.onClick([&](const std::string&) {
                const auto count = deployCount.get();
                const auto& deploy = deployFor(count);
                entries.update([&](std::vector<Timeline::Entry> current) {
                    current.push_back(Timeline::Entry{
                        .id = std::format("e{}", count),
                        .title = std::format("{} deployed {}", deploy.service, deploy.version),
                        .timestamp = "just now",
                        .description = "",
                    });
                    return current;
                });
                deployCount.update([](std::uint64_t n) { return n + 1; });
            });

            Timeline timeline("deploy-timeline");
            for (const auto& entry : entries.get()) {
                timeline.addEntry(entry);
            }

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(countLabel.build());
            root.addChild(addButton.build());
            root.addChild(timeline.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, entries, deployCount);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTimelineDsl, runTimelineExplicit);
}
