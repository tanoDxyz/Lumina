// LogPanel: a live-tailing log fed by a background timer, the same shape
// live_chart_example.cpp already established for LiveChart -- see that
// file's own top comment for the general pattern (Server::runEvery()
// firing on the event-loop thread, so nothing here needs its own
// defer() wrapper). This is also the one piece of the project's own
// founding demo goal (lumina-build-plan.md's Phase 3: "connection count,
// request latency chart, and a log tail") LiveChart didn't already cover.
//
// Same no-`--style` exception as live_chart_example.cpp, for the same
// reason: `log`'s rolling window is a long-lived object mutated in place
// via push(), not rebuilt fresh from a State<T> snapshot each render --
// see LogPanel.h's own doc comment.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/LogPanel.h"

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
using lumina::widgets::LogPanel;

namespace {
    struct SyntheticLine {
        const char* text;
        LogPanel::Level level;
    };

    // A small fixed pool of representative server-log lines, cycled
    // deterministically by tick -- same "believable, not statistically
    // real" stance live_chart_example.cpp's own syntheticSample() takes,
    // for the same reason (a reproducible demo, not statistical realism).
    const SyntheticLine& lineFor(std::uint64_t tick) {
        static const SyntheticLine pool[] = {
            {"connection 7 opened (3 active)", LogPanel::Level::Info},
            {"GET /api/status 200 in 4ms", LogPanel::Level::Info},
            {"cache miss for key 'session:9f2a'", LogPanel::Level::Info},
            {"retrying upstream request (attempt 2/3)", LogPanel::Level::Warn},
            {"request queue depth: 42 (above soft limit)", LogPanel::Level::Warn},
            {"connection 4 closed (code 1001)", LogPanel::Level::Info},
            {"upstream request failed: connection reset", LogPanel::Level::Error},
            {"GET /api/widgets 200 in 11ms", LogPanel::Level::Info},
            {"disk usage at 81% on /var/lib/lumina", LogPanel::Level::Warn},
            {"unhandled exception in worker 3: null deref", LogPanel::Level::Error},
        };
        constexpr std::size_t count = sizeof(pool) / sizeof(pool[0]);
        return pool[tick % count];
    }
} // namespace

int main(int argc, char** argv) {
    auto config = lumina::config::ConfigLoader::load(argc, argv);

    // The log's rolling window lives here, not in a State<T> -- see this
    // file's own top comment. `log` is mutated in place by the ticker
    // below and simply read (via .build()) by every render.
    LogPanel log("app-log", /*capacity=*/200, 18.0f, 260.0f);
    log.style().border = lumina::style::Border{1.0f, lumina::style::Color::rgb(60, 60, 60)};

    lumina::core::State<bool> streaming(true);
    lumina::core::State<std::uint64_t> lineCount(0);

    auto buildUi = [&] {
        return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
            Label("status-label",
                  std::format("{} -- {} lines ({})", streaming.get() ? "Streaming" : "Paused",
                               lineCount.get(), log.isStickingToBottom() ? "following" : "scroll-paused"));

            Row(RowProps{.id = "controls", .gap = 8}, [&] {
                Button("toggle-btn", streaming.get() ? "Pause" : "Resume").onClick([&](const std::string&) {
                    streaming.update([](bool s) { return !s; });
                });
            });

            // Not a bare `LogPanel(...)` temporary -- see LiveChart's own
            // example for why (constructing fresh each render would
            // reset the rolling window, exactly what a *live* feed must
            // not do). `log` is declared once above and outlives every
            // render.
            lumina::core::registerWithCurrentParent(log.build());
        }).build();
    };

    lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
    server.renderOn(buildUi, streaming, lineCount);

    // No scroll wiring here -- LogPanel registers its own "scroll"
    // handler internally (see LogPanel.h's build() doc comment), the
    // same "just works" bar Button::onClick() sets. One consequence
    // worth knowing: since nothing here calls renderAll() on scroll, the
    // "following"/"scroll-paused" status above only catches up on the
    // next render that happens for some other reason (the next pushed
    // line while streaming, at most 500ms away below) -- fine for this
    // demo, but the label can lag by up to one tick behind an actual
    // scroll gesture rather than updating the instant it happens.

    // Always runs already on the event-loop thread (see
    // Server::runEvery()'s own doc comment) -- no defer() wrapper needed
    // here, unlike the hand-rolled TickBroadcaster this replaced.
    std::uint64_t tick = 0;
    server.runEvery(std::chrono::milliseconds(500), [&] {
        ++tick;
        if (!streaming.get()) return;
        const auto& line = lineFor(tick);
        log.push(line.text, line.level);
        // lineCount's own State<T> subscriber (wired via renderOn()
        // above) is what actually triggers the re-render -- pushed
        // *before* this line so the render it triggers already reflects
        // the new line, same ordering live_chart_example.cpp uses for
        // the identical reason.
        lineCount.update([](std::uint64_t n) { return n + 1; });
    });

    server.runWithSignalHandling();
    return 0;
}
