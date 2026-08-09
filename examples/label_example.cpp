// Label: the simplest file in the widget gallery -- one State<int> cycling
// through a fixed array of 3 short messages, one Button that advances it,
// one Label showing the current message. Same shape as button_example.cpp's
// own top comment describes for every widget-gallery example:
// runLabelDsl() and runLabelExplicit() build and serve the identical app
// two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Label itself (see lumina/widgets/Label.h) has no events at all -- it's
// pure text display, formalizing the same "#click-count"-style text-node
// pattern Button's own counter demo uses. The interesting part isn't
// Label, it's that its text is fully server-driven state, exactly the same
// principle as everything else in this codebase: kMessages never changes,
// only which index into it is currently selected.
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

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runLabelDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> messageIndex(0);

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("message", std::string(kMessages[messageIndex.get() % kMessages.size()]));
                // Button::onClick() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens before that Server exists,
                // so this first .onClick() call is a no-op; see
                // button_example.cpp's own comment at its Button() call
                // site for the full explanation of why that's harmless.
                Button("next-message-btn", "Next Message").onClick([&messageIndex](const std::string&) {
                    messageIndex.update([](int i) { return (i + 1) % static_cast<int>(kMessages.size()); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render whenever messageIndex changes, and also on every
        // connection open/close" into this one call -- equivalent to the
        // subscribe() + onConnectionsChanged() pair button_example.cpp
        // spells out by hand, which remains the from-scratch reference for
        // what this convenience does under the hood.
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

        // Identical wiring to runLabelDsl() above -- see its own comment,
        // and button_example.cpp's from-scratch version, for what this
        // renderOn() call is actually doing.
        server.renderOn(buildUi, messageIndex);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runLabelDsl, runLabelExplicit);
}
