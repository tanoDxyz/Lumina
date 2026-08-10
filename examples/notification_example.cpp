// NotificationCenter: a stacked, auto-dismissing toast queue -- pushed
// here by button clicks for a self-contained demo (a real app pushes from
// wherever something worth telling the reader happens: a finished
// background job, a failed request, another connection's activity), and
// auto-dismissed by one shared, low-frequency sweep -- see
// NotificationCenter.h's own top comment for why eviction is swept
// rather than timed per-toast.
//
// Same no-`--style` exception as live_chart_example.cpp/live_log_example.cpp,
// for the same reason: `toasts` is a long-lived object mutated in place
// via push()/sweep(), not rebuilt fresh from a State<T> snapshot each
// render -- see NotificationCenter.h's own doc comment.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/NotificationCenter.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::widgets::Button;
using lumina::widgets::Label;
using lumina::widgets::NotificationCenter;

int main(int argc, char** argv) {
    auto config = lumina::config::ConfigLoader::load(argc, argv);

    // `toasts` lives here, not in a State<T> -- see this file's own top
    // comment. Mutated in place by button clicks (push) and the sweeper
    // below (sweep), simply read (via .build()) by every render.
    NotificationCenter toasts("toasts");
    lumina::core::State<std::uint64_t> pushCount(0);

    auto buildUi = [&] {
        return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
            Label("status-label",
                  std::format("{} notifications pushed -- {} currently visible",
                               pushCount.get(), toasts.size()));

            Row(RowProps{.id = "controls", .gap = 8}, [&] {
                Button("info-btn", "Info").onClick([&](const std::string&) {
                    toasts.push("Here's something worth knowing.", NotificationCenter::Level::Info);
                    pushCount.update([](std::uint64_t n) { return n + 1; });
                });
                Button("success-btn", "Success").onClick([&](const std::string&) {
                    toasts.push("Saved successfully.", NotificationCenter::Level::Success);
                    pushCount.update([](std::uint64_t n) { return n + 1; });
                });
                Button("warn-btn", "Warn").onClick([&](const std::string&) {
                    toasts.push("Running low on disk space.", NotificationCenter::Level::Warn);
                    pushCount.update([](std::uint64_t n) { return n + 1; });
                });
                Button("error-btn", "Error").onClick([&](const std::string&) {
                    toasts.push("Something went wrong.", NotificationCenter::Level::Error);
                    pushCount.update([](std::uint64_t n) { return n + 1; });
                });
            });

            // Not a bare `NotificationCenter(...)` temporary -- see
            // LiveChart/LogPanel's own examples for why (constructing
            // fresh each render would forget every toast that's still
            // supposed to be counting down). `toasts` is declared once
            // above and outlives every render.
            lumina::core::registerWithCurrentParent(toasts.build());
        }).build();
    };

    lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
    server.renderOn(buildUi, pushCount);

    // One shared, low-frequency sweep drives every toast's expiry -- see
    // NotificationCenter.h's own top comment for why this beats a timer
    // per toast. 500ms is well under the shortest toast duration (4s
    // default), so nothing lingers more than half a second past when it
    // was actually due to disappear. Always runs already on the
    // event-loop thread (see Server::runEvery()'s own doc comment), so
    // this can call renderAll() directly -- no defer() wrapper needed.
    // Only re-renders when the sweep actually removed something --
    // renderAll() would no-op on an empty diff either way, but skipping
    // the call entirely means an idle app with no visible toasts costs
    // nothing every 500ms, not just "costs nothing over the wire."
    server.runEvery(std::chrono::milliseconds(500), [&] {
        const std::size_t before = toasts.size();
        toasts.sweep();
        if (toasts.size() != before) {
            server.renderAll(buildUi);
        }
    });

    server.runWithSignalHandling();
    return 0;
}
