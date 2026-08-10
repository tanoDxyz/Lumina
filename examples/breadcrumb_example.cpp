// Breadcrumb: a file-path-style trail -- one State<std::vector<std::string>>
// holding the current path's segment ids, a Breadcrumb built fresh from
// it every render, "Go deeper"/"Go to root" buttons to grow/reset the
// path so truncation actually kicks in past maxVisible. Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runBreadcrumbDsl() and runBreadcrumbExplicit() build and serve
// the identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Breadcrumb.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Breadcrumb;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    // A fixed pool of folder names, cycled by depth -- enough to watch
    // the trail grow past maxVisible (4) and start collapsing.
    const std::string& folderNameAt(std::size_t depth) {
        static const std::string pool[] = {"src", "widgets", "detail", "tests", "examples", "docs"};
        return pool[depth % (sizeof(pool) / sizeof(pool[0]))];
    }

    int runBreadcrumbDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> depth(1);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("depth-label", std::to_string(depth.get() + 1) + " segment(s)");

                Row(RowProps{.id = "controls", .gap = 8}, [&] {
                    Button("deeper-btn", "Go deeper")
                        .onClick([&](const std::string&) { depth.update([](int d) { return d + 1; }); });
                    Button("root-btn", "Go to root").onClick([&](const std::string&) { depth.set(0); });
                });

                Breadcrumb breadcrumb("crumbs", /*maxVisible=*/4);
                breadcrumb.addSegment({.id = "root", .label = "root"});
                for (int i = 0; i < depth.get(); ++i) {
                    breadcrumb.addSegment({.id = "seg" + std::to_string(i), .label = folderNameAt(i)});
                }
                breadcrumb.onClick([&](const std::string& segmentId) {
                    // Jump back to whichever segment was clicked: "root"
                    // resets to 0, "segN" truncates to depth N+1.
                    if (segmentId == "root") {
                        depth.set(0);
                    } else if (segmentId.starts_with("seg")) {
                        try {
                            depth.set(std::stoi(segmentId.substr(3)) + 1);
                        } catch (const std::exception&) {
                        }
                    }
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, depth);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runBreadcrumbDsl() line for line.
    int runBreadcrumbExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> depth(1);

        auto buildUi = [&] {
            Label depthLabel("depth-label", std::to_string(depth.get() + 1) + " segment(s)");

            Button deeperButton("deeper-btn", "Go deeper");
            deeperButton.onClick([&](const std::string&) { depth.update([](int d) { return d + 1; }); });
            Button rootButton("root-btn", "Go to root");
            rootButton.onClick([&](const std::string&) { depth.set(0); });

            Row controls("controls");
            controls.style().gap = 8;
            controls.addChild(deeperButton.build()).addChild(rootButton.build());

            Breadcrumb breadcrumb("crumbs", 4);
            breadcrumb.addSegment({.id = "root", .label = "root"});
            for (int i = 0; i < depth.get(); ++i) {
                breadcrumb.addSegment({.id = "seg" + std::to_string(i), .label = folderNameAt(i)});
            }
            breadcrumb.onClick([&](const std::string& segmentId) {
                if (segmentId == "root") {
                    depth.set(0);
                } else if (segmentId.starts_with("seg")) {
                    try {
                        depth.set(std::stoi(segmentId.substr(3)) + 1);
                    } catch (const std::exception&) {
                    }
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(depthLabel.build());
            root.addChild(controls.build());
            root.addChild(breadcrumb.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, depth);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runBreadcrumbDsl, runBreadcrumbExplicit);
}
