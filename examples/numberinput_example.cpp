// NumberInput: a quantity picker -- one State<double>, one Label reflecting
// it, one NumberInput that sets it. Same shape as every widget example (see
// button_example.cpp): runNumberInputDsl() and runNumberInputExplicit()
// build the same app two ways; main() picks via `--style=dsl|explicit`
// (default: dsl) through support/ExampleCli.h.
//
// NumberInput reports its value as a plain numeric string (see
// NumberInput.h), so the onChange handler parses it with std::stod inside
// a try/catch that ignores malformed input rather than crash.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/NumberInput.h"

#include "support/ExampleCli.h"

#include <exception>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::NumberInput;

namespace {
    // Builder DSL version: a bare `Widget(...)` statement inside Column's
    // body lambda attaches itself as a child automatically -- no
    // `.addChild()` calls below. See Builder.h, and its @warning about
    // named locals registering at scope exit, not declaration.
    int runNumberInputDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> quantity(1.0);

        // Called fresh on every render -- no persistent widget tree, just
        // plain C++ describing what the page looks like right now (see
        // State<T>'s doc comment).
        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("numberinput-status", "Quantity: " + std::to_string(static_cast<int>(quantity.get())));
                // This first buildUi() call happens before the Server below
                // exists, so .onChange() here is a no-op -- harmless, since
                // this build only produces the initial static HTML; every
                // later buildUi() call registers the handler for real.
                NumberInput("quantity-input", quantity.get()).onChange([&quantity](const std::string& value) {
                    try {
                        quantity.set(std::stod(value));
                    } catch (const std::exception&) {
                        // ignore malformed input rather than crash
                    }
                });
            }).build();
        };
        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // renderOn() re-renders on quantity changing, plus on every
        // connection open/close -- equivalent to the explicit
        // subscribe()+onConnectionsChanged() pair spelled out by hand in
        // button_example.cpp.
        server.renderOn(buildUi, quantity);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: same app, built the traditional way -- named
    // locals attached via `.addChild()` instead of the DSL above.
    // Identical VNode tree and wire behavior.
    int runNumberInputExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> quantity(1.0);

        auto buildUi = [&] {
            Label statusLabel("numberinput-status", "Quantity: " + std::to_string(static_cast<int>(quantity.get())));
            NumberInput quantityInput("quantity-input", quantity.get());
            quantityInput.onChange([&quantity](const std::string& value) {
                try {
                    quantity.set(std::stod(value));
                } catch (const std::exception&) {
                    // ignore malformed input rather than crash
                }
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(statusLabel.build());
            root.addChild(quantityInput.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());

        // Same renderOn() wiring as runNumberInputDsl() above.
        server.renderOn(buildUi, quantity);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runNumberInputDsl, runNumberInputExplicit);
}
