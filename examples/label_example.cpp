// Label: the simplest file in the widget gallery -- one State<int> cycling
// through a fixed array of 3 short messages, one Button that advances it,
// one Label showing the current message. Like every widget example:
// runLabelDsl()/runLabelExplicit() build and serve the same app two ways,
// picked by main() via `--style=dsl|explicit` (default: dsl) through
// support/ExampleCli.h.
//
// Label has no events of its own -- pure text display. kMessages never
// changes; only which index into it is currently selected.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <array>
#include <string>
#include <string_view>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    constexpr std::array<std::string_view, 3> kMessages = {
        "Hello!", "Lumina is server-authoritative.", "Every render is a full rebuild."};

    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` below. See lumina/core/Builder.h for the mechanism.
    int runLabelDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> messageIndex(0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("message", std::string(kMessages[messageIndex.get() % kMessages.size()]));
                // Registers with whatever Server is currently running --
                // this first buildUi() call happens before the Server
                // below exists, so this registration is a harmless no-op.
                Button("next-message-btn", "Next Message").onClick([&messageIndex](const std::string&) {
                    messageIndex.update([](int i) { return (i + 1) % static_cast<int>(kMessages.size()); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, messageIndex);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runLabelDsl() line for line.
    int runLabelExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> messageIndex(0);

        auto buildUi = [&] {
            Label messageLabel("message", std::string(kMessages[messageIndex.get() % kMessages.size()]));
            Button nextButton("next-message-btn", "Next Message");
            nextButton.onClick([&messageIndex](const std::string&) {
                messageIndex.update([](int i) { return (i + 1) % static_cast<int>(kMessages.size()); });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(messageLabel.build());
            root.addChild(nextButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        server.renderOn(buildUi, messageIndex);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runLabelDsl, runLabelExplicit);
}
