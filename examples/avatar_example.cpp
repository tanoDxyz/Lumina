// Avatar: a "who's selected" demo -- one State<int> indexing into a
// fixed local roster of 3 names, one Label showing the current name,
// and one Avatar showing its initial.
//
// runAvatarDsl() and runAvatarExplicit() build and serve the same app
// two ways; main() picks via `--style=dsl|explicit` (default: dsl)
// through support/ExampleCli.h.
//
// Avatar has no events of its own, so like every other passive widget
// here it's driven from a Button's onClick(). It already falls back
// to a visible gray circle when no style().background is set (see
// Avatar.cpp), so this demo leaves style() untouched.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Avatar.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <array>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Avatar;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    // Fixed roster the demo cycles through -- not State itself, just the
    // data State<int>'s index below points into.
    constexpr std::array<const char*, 3> kPeople = {"Ada Lovelace", "Alan Turing", "Grace Hopper"};

    // Builder DSL: a bare `Widget(...)` statement inside a body lambda
    // attaches itself as a child automatically -- no `.addChild()`
    // call below. See lumina/core/Builder.h, and its @warning: a
    // *named* local registers when it goes out of scope, not at the
    // line it's declared.
    int runAvatarDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> personIndex(0);

        // Called fresh on every render -- no persistent widget tree,
        // just C++ describing the page right now (see State<T>'s doc
        // comment).
        auto buildUi = [&] {
            const std::string name = kPeople[personIndex.get()];
            const std::string initial = name.substr(0, 1);
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Avatar("person-avatar", initial);
                Label("person-name", name);
                // onClick() registers with whatever Server is
                // currently running (see EventBinding.h). This first
                // buildUi() call happens before the Server exists, so
                // this .onClick() is a no-op -- harmless, since this
                // call's only job is producing the initial HTML; every
                // later buildUi() call registers correctly.
                Button("next-person-btn", "Next Person").onClick([&personIndex](const std::string&) {
                    personIndex.update([](int i) { return (i + 1) % static_cast<int>(kPeople.size()); });
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // renderOn() folds "re-render on personIndex changing, plus on
        // every connection open/close" into one call -- see
        // button_example.cpp's explicit version for what it does under
        // the hood.
        server.renderOn(buildUi, personIndex);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, every widget a named local attached
    // via `.addChild()`; compare against runAvatarDsl() line for line.
    int runAvatarExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<int> personIndex(0);

        auto buildUi = [&] {
            const std::string name = kPeople[personIndex.get()];
            const std::string initial = name.substr(0, 1);

            Avatar personAvatar("person-avatar", initial);
            Label personName("person-name", name);
            Button nextButton("next-person-btn", "Next Person");
            nextButton.onClick([&personIndex](const std::string&) {
                personIndex.update([](int i) { return (i + 1) % static_cast<int>(kPeople.size()); });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(personAvatar.build());
            root.addChild(personName.build());
            root.addChild(nextButton.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runAvatarDsl() above.
        server.renderOn(buildUi, personIndex);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runAvatarDsl, runAvatarExplicit);
}
