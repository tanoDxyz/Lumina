// Picker: a two-option dropdown -- one State<std::string> holding the
// currently selected option's id, a Picker rendering both options as a
// <select>, and a Label reflecting the selected option's display text.
// Same shape as button_example.cpp (see that file's own top comment for
// the general pattern every widget-gallery example follows):
// runPickerDsl() and runPickerExplicit() build and serve the identical
// app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Picker::onChange() (see lumina/core/EventBinding.h) registers the
// change handler directly at the picker's own declaration, in place of a
// separate `server.events().on("mode-picker", "change", ...)` call
// elsewhere in the file -- works identically in both styles below. The
// client always reports one of Picker's own configured option ids as
// `value` (a <select>'s value can only ever be one of its own
// <option>s), so the handler below can call mode.set(value) directly
// with no validation needed.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Picker.h"

#include "support/ExampleCli.h"

#include <string>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Picker;

namespace {
    // Maps a selected option's id back to its display text, for the
    // Label below -- falls back to `value` itself if somehow unmatched
    // (shouldn't happen here, since mode.set() is only ever called with
    // one of Picker's own option ids, but a Label showing a raw id
    // instead of crashing is a more graceful failure than either).
    std::string labelFor(const std::vector<Picker::Option>& options, const std::string& value) {
        for (const auto& option : options) {
            if (option.first == value) {
                return option.second;
            }
        }
        return value;
    }

    // Builder DSL version: a bare `Widget(...)` statement, written inside
    // Column's body lambda, attaches itself as a child automatically -- no
    // `.addChild()` call anywhere below. See lumina/core/Builder.h for the
    // mechanism, and its own @warning for the one sharp edge (a *named*
    // local registers when it goes out of scope, not at the line it's
    // declared) worth knowing before reaching for this on a bigger tree.
    int runPickerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<Picker::Option> options = {{"a", "Mode A"}, {"b", "Mode B"}};
        lumina::core::State<std::string> mode("a");

        // Called fresh on every render -- there's no persistent widget
        // tree anywhere, just plain C++ describing what the page should
        // look like *right now* (see State<T>'s own doc comment for why
        // that's the model everywhere in Lumina, not just here).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selected", "Selected: " + labelFor(options, mode.get()));
                // Picker::onChange() registers with whatever Server is
                // *currently running* (see EventBinding.h) -- but this
                // first buildUi() call happens as an argument to the
                // Server constructor below, i.e. before that Server
                // exists, so this first .onChange() call is a no-op
                // (nothing to register with yet). That's fine: this
                // first build's only job is producing the static page's
                // initial HTML, not wiring anything live, and by the
                // time any real selection could possibly arrive -- which
                // needs a browser to load the page and open a WebSocket
                // connection first -- the Server has long since finished
                // constructing, and every buildUi() call after this one
                // correctly registers the handler.
                Picker("mode-picker", options, mode.get()).onChange([&mode](const std::string& value) {
                    mode.set(value);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on mode changing, and also on every connection
        // open/close" into one call -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp (examples/button_example.cpp), which remains
        // the from-scratch reference for what this convenience actually
        // does under the hood.
        server.renderOn(buildUi, mode);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way --
    // every widget a named local, attached via `.addChild()` -- instead of
    // the builder DSL above. Produces an identical VNode tree and identical
    // wire behavior; compare against runPickerDsl() line for line.
    int runPickerExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<Picker::Option> options = {{"a", "Mode A"}, {"b", "Mode B"}};
        lumina::core::State<std::string> mode("a");

        auto buildUi = [&] {
            Label selectedLabel("selected", "Selected: " + labelFor(options, mode.get()));
            Picker modePicker("mode-picker", options, mode.get());
            modePicker.onChange([&mode](const std::string& value) {
                mode.set(value);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(selectedLabel.build());
            root.addChild(modePicker.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Identical wiring to runPickerDsl() above -- see its own comment
        // for what renderOn() is actually doing.
        server.renderOn(buildUi, mode);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runPickerDsl, runPickerExplicit);
}
