// Picker: a two-option dropdown -- one State<std::string> holding the
// selected option's id, a Picker rendering both options as a <select>,
// and a Label reflecting the selected option's display text. Same shape
// as every widget example (see button_example.cpp): runPickerDsl() and
// runPickerExplicit() build the same app two ways; main() picks via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// A <select>'s value can only ever be one of its own <option>s, so the
// client always reports one of Picker's configured option ids as
// `value` -- the onChange handler can call mode.set(value) directly with
// no validation needed.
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
    // Maps a selected option's id back to its display text, for the Label
    // below -- falls back to `value` itself if somehow unmatched
    // (shouldn't happen, but a raw id beats crashing).
    std::string labelFor(const std::vector<Picker::Option>& options, const std::string& value) {
        for (const auto& option : options) {
            if (option.first == value) {
                return option.second;
            }
        }
        return value;
    }

    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` calls below. See Builder.h, and its @warning about
    // named locals registering at scope exit, not declaration.
    int runPickerDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::vector<Picker::Option> options = {{"a", "Mode A"}, {"b", "Mode B"}};
        lumina::core::State<std::string> mode("a");

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now (see
        // State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selected", "Selected: " + labelFor(options, mode.get()));
                // This first buildUi() call happens before the Server below
                // exists, so .onChange() here is a no-op -- harmless, since
                // this build only produces the initial static HTML; every
                // later buildUi() call registers the handler for real.
                Picker("mode-picker", options, mode.get()).onChange([&mode](const std::string& value) {
                    mode.set(value);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // renderOn() re-renders on mode changing, plus on every connection
        // open/close -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pattern spelled out by hand in
        // button_example.cpp.
        server.renderOn(buildUi, mode);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built the traditional way -- named
    // locals attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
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

        // Same renderOn() wiring as runPickerDsl() above.
        server.renderOn(buildUi, mode);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runPickerDsl, runPickerExplicit);
}
