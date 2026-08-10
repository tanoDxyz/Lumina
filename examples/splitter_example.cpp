// Splitter: two panes with a draggable handle between them -- one
// State<double> (the split ratio) driving the layout, plus a real,
// ordinary interactive widget in *each* pane (a Button+Label counter on
// the left, a Slider+Label on the right) so it's obvious panes hold
// actual widget trees, not placeholder text, and that they keep working
// -- clicking, dragging the slider -- while the pane around them resizes
// live. The second widget built on the pointer-drag primitive (see
// Knob.h's own top comment for the first, and www/index.html's own doc
// comment on data-lumina-drag for the primitive itself). Same shape as
// button_example.cpp's own top comment describes for every widget-gallery
// example: runSplitterDsl() and runSplitterExplicit() build and serve the
// identical app two different ways, and main() picks between them via
// `--style=dsl|explicit` (default: dsl) using the shared dispatcher in
// support/ExampleCli.h.
//
// Drag the divider in the browser -- both panes resize live while
// dragging (see onDrag() below), not just on release. Wired to both
// "drag" and "dragend" -- same shape knob_example.cpp uses, safe here
// because ratioForPosition() is absolute (see its own doc comment),
// unlike an increment-on-current-ratio formula would be.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/style/Color.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Slider.h"
#include "lumina/widgets/Splitter.h"

#include "support/ExampleCli.h"

#include <format>
#include <string>
#include <utility>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::Slider;
using lumina::widgets::Splitter;

namespace {
    constexpr float kSplitterWidth = 480.0f;
    constexpr float kSplitterHeight = 240.0f;

    // Splitter never parses its own "x,y" drag payload (see Knob.h's own
    // top comment, which this mirrors) -- this is the one-line split
    // every pointer-drag consumer does.
    std::pair<double, double> parseXY(const std::string& value) {
        const auto commaPos = value.find(',');
        return {std::stod(value.substr(0, commaPos)), std::stod(value.substr(commaPos + 1))};
    }

    // Left pane: a Button+Label click counter -- a real, ordinary
    // interactive widget, proving it keeps working (and, past the first
    // click, keeps its own place in the tree correctly keyed) as the
    // pane it lives in resizes live around it.
    lumina::core::VNode buildCounterPane(int count, lumina::core::State<int>& counter) {
        Column pane("left-pane");
        pane.style().gap = 12;
        pane.style().padding = lumina::style::EdgeInsets::all(12);
        pane.style().background = lumina::style::Color::rgb(0x2a, 0x3f, 0x5f);

        Label countLabel("count-label", "Clicks: " + std::to_string(count));
        Button incrementButton("increment-btn", "Click me");
        incrementButton.onClick([&counter](const std::string&) {
            counter.update([](int current) { return current + 1; });
        });

        pane.addChild(countLabel.build());
        pane.addChild(incrementButton.build());
        return pane.build();
    }

    // Right pane: a Slider+Label -- a second, differently-shaped
    // interactive widget (its own drag gesture, unrelated to the
    // splitter's own), so it's clear any ordinary widget works inside a
    // pane, not just a button.
    lumina::core::VNode buildSliderPane(double value, lumina::core::State<double>& sliderValue) {
        Column pane("right-pane");
        pane.style().gap = 12;
        pane.style().padding = lumina::style::EdgeInsets::all(12);
        pane.style().background = lumina::style::Color::rgb(0x3f, 0x2a, 0x5f);

        Label valueLabel("value-label", "Value: " + std::to_string(static_cast<int>(value)));
        Slider slider("value-slider", 0, 100, value);
        slider.onChange([&sliderValue](const std::string& newValue) {
            try {
                sliderValue.set(std::stod(newValue));
            } catch (const std::exception&) {
                // Ignore malformed input rather than crash.
            }
        });

        pane.addChild(valueLabel.build());
        pane.addChild(slider.build());
        return pane.build();
    }

    int runSplitterDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> ratio(0.5);
        lumina::core::State<int> clickCount(0);
        lumina::core::State<double> sliderValue(50.0);

        // Wired to both "drag" (continuous, throttled client-side -- see
        // www/index.html's own doc comment) and "dragend" (the final
        // position, guaranteed to arrive even if it lands inside a
        // throttle window that would have swallowed a "drag" report) so
        // the committed ratio is always accurate at the end of a
        // gesture, not just approximately so -- same reasoning
        // knob_example.cpp uses, safe here for the same reason it's safe
        // there: ratioForPosition() is absolute, not incremental.
        auto handleDrag = [&ratio](const std::string& payload) {
            const auto [x, y] = parseXY(payload);
            ratio.set(Splitter::ratioForPosition(x, kSplitterWidth, 0.1, 0.9));
        };

        auto buildUi = [&] {
            // Built *before* the Column below opens its own builder
            // scope -- both buildCounterPane()/buildSliderPane() declare
            // named-local widgets internally (a Column plus its own
            // children, addChild()-ed by hand), and destroying a named
            // local while some *enclosing* scope is active auto-
            // registers it there too, a second time, alongside the
            // explicit setFirstPane()/setSecondPane() below -- the same
            // double-registration hazard this file's own header comment
            // and gallery_example.cpp's own top comment already warn
            // about for a Tooltip-wrapped widget, just triggered here by
            // a plain helper function instead. Calling them here, before
            // any active scope exists, means their own internal
            // destructors find no "current parent" to register into --
            // the same safe no-op every other buildXyz()-style helper in
            // this catalog already relies on.
            lumina::core::VNode firstPane = buildCounterPane(clickCount.get(), clickCount);
            lumina::core::VNode secondPane = buildSliderPane(sliderValue.get(), sliderValue);

            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label(
                    "ratio-label",
                    std::format(
                        "Left: {}px  ·  Right: {}px", static_cast<int>(ratio.get() * kSplitterWidth),
                        static_cast<int>((1.0 - ratio.get()) * kSplitterWidth)));

                Splitter splitter("main-splitter", ratio.get(), kSplitterWidth, kSplitterHeight);
                splitter.setFirstPane(std::move(firstPane));
                splitter.setSecondPane(std::move(secondPane));
                splitter.onDrag(handleDrag);
                splitter.onDragEnd(handleDrag);
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, ratio, clickCount, sliderValue);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runSplitterDsl() line for line.
    int runSplitterExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<double> ratio(0.5);
        lumina::core::State<int> clickCount(0);
        lumina::core::State<double> sliderValue(50.0);

        auto handleDrag = [&ratio](const std::string& payload) {
            const auto [x, y] = parseXY(payload);
            ratio.set(Splitter::ratioForPosition(x, kSplitterWidth, 0.1, 0.9));
        };

        auto buildUi = [&] {
            Label ratioLabel(
                "ratio-label",
                std::format(
                    "Left: {}px  ·  Right: {}px", static_cast<int>(ratio.get() * kSplitterWidth),
                    static_cast<int>((1.0 - ratio.get()) * kSplitterWidth)));

            Splitter splitter("main-splitter", ratio.get(), kSplitterWidth, kSplitterHeight);
            splitter.setFirstPane(buildCounterPane(clickCount.get(), clickCount));
            splitter.setSecondPane(buildSliderPane(sliderValue.get(), sliderValue));
            splitter.onDrag(handleDrag);
            splitter.onDragEnd(handleDrag);

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(ratioLabel.build());
            root.addChild(splitter.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, ratio, clickCount, sliderValue);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runSplitterDsl, runSplitterExplicit);
}
