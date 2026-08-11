// TextArea: a notes field with a live character count -- one
// State<std::string>, one Label showing its length, one TextArea that
// sets it. Like every widget example:
// runTextAreaDsl()/runTextAreaExplicit() build and serve the same app
// two ways, picked by main() via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// TextArea::onChange() (see EventBinding.h) registers the handler right
// at the field's declaration, instead of a separate
// `server.events().on(...)` call. Fires on "change" (blur), not every
// keystroke -- same timing as TextInput -- and the value is already a
// plain std::string, so the handler just stores it.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/TextArea.h"

#include "support/ExampleCli.h"

#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::TextArea;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` calls below. See Builder.h for the mechanism, and its
    // @warning for the one sharp edge: a *named* local registers when it
    // goes out of scope, not at its declaration.
    int runTextAreaDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> notes("");

        // Called fresh on every render -- plain C++ describing what the
        // page should look like *right now*, not a persistent widget tree.
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("char-count", "Characters: " + std::to_string(notes.get().size()));
                // This first buildUi() call happens before the Server
                // below exists, so this .onChange() is a no-op -- fine,
                // since this call's only job is the initial HTML. Every
                // later buildUi() call (once a real Server exists)
                // registers the handler correctly.
                TextArea("notes-textarea", notes.get())
                    .onChange([&notes](const std::string& value) { notes.set(value); });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see Server.hpp) folds "re-render on notes
        // changing, plus on every connection open/close" into one call --
        // equivalent to the explicit subscribe()+onConnectionsChanged()
        // pair spelled out by hand in button_example.cpp.
        server.renderOn(buildUi, notes);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the same app built the traditional way -- every
    // widget a named local, attached via `.addChild()`. Produces an
    // identical VNode tree and wire behavior; compare line for line
    // against runTextAreaDsl().
    int runTextAreaExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> notes("");

        auto buildUi = [&] {
            Label charCountLabel("char-count", "Characters: " + std::to_string(notes.get().size()));
            TextArea notesTextArea("notes-textarea", notes.get());
            notesTextArea.onChange([&notes](const std::string& value) { notes.set(value); });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(charCountLabel.build());
            root.addChild(notesTextArea.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same renderOn() wiring as runTextAreaDsl() above.
        server.renderOn(buildUi, notes);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTextAreaDsl, runTextAreaExplicit);
}
