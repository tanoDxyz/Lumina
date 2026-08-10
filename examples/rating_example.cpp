// Rating: a click-to-set star rating -- one State<int>, one Rating, one
// Label showing the current value. Same shape as button_example.cpp's own
// top comment describes for every widget-gallery example: runRatingDsl()
// and runRatingExplicit() build and serve the identical app two different
// ways, and main() picks between them via `--style=dsl|explicit`
// (default: dsl) using the shared dispatcher in support/ExampleCli.h.
//
// Hover a star in the browser before clicking -- the preview (stars 1..K
// lighting up) is pure CSS (see www/index.html's own `.lumina-rating-star`
// rules and Rating.h's own doc comment); nothing round-trips to the
// server until an actual click reports a new value.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Rating.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Rating;

namespace {
    int runRatingDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> value(0);

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("value-label",
                      value.get() == 0 ? "Not rated yet" : "Rated: " + std::to_string(value.get()) + "/5");

                Rating("stars", value.get()).onClick([&](const std::string& clicked) {
                    try {
                        value.set(std::stoi(clicked));
                    } catch (const std::exception&) {
                    }
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, value);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runRatingDsl() line for line.
    int runRatingExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> value(0);

        auto buildUi = [&] {
            Label valueLabel("value-label",
                              value.get() == 0 ? "Not rated yet" : "Rated: " + std::to_string(value.get()) + "/5");

            Rating stars("stars", value.get());
            stars.onClick([&](const std::string& clicked) {
                try {
                    value.set(std::stoi(clicked));
                } catch (const std::exception&) {
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(valueLabel.build());
            root.addChild(stars.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, value);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runRatingDsl, runRatingExplicit);
}
