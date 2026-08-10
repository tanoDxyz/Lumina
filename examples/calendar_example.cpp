// Calendar: a month grid backed by two State<int> (year, month) plus one
// State<std::string> (selectedDate) -- onNavigate() parses the "YYYY-MM"
// it reports back into year/month (month/year rollover already computed
// server-side by Calendar itself, see Calendar.h's own doc comment), and
// onSelect() reports the clicked day's full ISO date directly. Same shape
// as button_example.cpp's own top comment describes for every
// widget-gallery example: runCalendarDsl() and runCalendarExplicit()
// build and serve the identical app two different ways, and main() picks
// between them via `--style=dsl|explicit` (default: dsl) using the shared
// dispatcher in support/ExampleCli.h.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Calendar.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <chrono>
#include <format>
#include <string>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Calendar;
using lumina::widgets::Label;

namespace {
    // Today, by the server's own clock -- see Calendar.h's own doc
    // comment on why this widget never assumes it on its own (a C++
    // server process has no reliable notion of the *browser's* time
    // zone); an app that cares about the visitor's local day would get
    // it from the client instead and pass it in the same way.
    std::string serverToday() {
        const auto days = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
        const std::chrono::year_month_day ymd{days};
        return std::format("{:04d}-{:02d}-{:02d}", static_cast<int>(ymd.year()),
                            static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
    }

    // "YYYY-MM" -> {year, month}; Calendar's own onNavigate() is the only
    // source of this string, so it's always well-formed.
    std::pair<int, int> parseYearMonth(const std::string& yearMonth) {
        return {std::stoi(yearMonth.substr(0, 4)), std::stoi(yearMonth.substr(5, 2))};
    }

    int runCalendarDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::string today = serverToday();
        const auto [todayYear, todayMonth] = parseYearMonth(today.substr(0, 7));

        lumina::core::State<int> year(todayYear);
        lumina::core::State<int> month(todayMonth);
        lumina::core::State<std::string> selectedDate("");

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selection-label",
                      selectedDate.get().empty() ? "No date selected" : "Selected: " + selectedDate.get());

                Calendar cal("cal", year.get(), month.get());
                cal.setToday(today);
                cal.setSelectedDate(selectedDate.get());
                cal.setEventDates({today}); // "today" doubles as a sample event marker
                cal.onSelect([&](const std::string& iso) { selectedDate.set(iso); });
                cal.onNavigate([&](const std::string& yearMonth) {
                    const auto [newYear, newMonth] = parseYearMonth(yearMonth);
                    year.set(newYear);
                    month.set(newMonth);
                });
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, year, month, selectedDate);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runCalendarDsl() line for line.
    int runCalendarExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        const std::string today = serverToday();
        const auto [todayYear, todayMonth] = parseYearMonth(today.substr(0, 7));

        lumina::core::State<int> year(todayYear);
        lumina::core::State<int> month(todayMonth);
        lumina::core::State<std::string> selectedDate("");

        auto buildUi = [&] {
            Label selectionLabel("selection-label",
                                  selectedDate.get().empty() ? "No date selected" : "Selected: " + selectedDate.get());

            Calendar cal("cal", year.get(), month.get());
            cal.setToday(today);
            cal.setSelectedDate(selectedDate.get());
            cal.setEventDates({today});
            cal.onSelect([&](const std::string& iso) { selectedDate.set(iso); });
            cal.onNavigate([&](const std::string& yearMonth) {
                const auto [newYear, newMonth] = parseYearMonth(yearMonth);
                year.set(newYear);
                month.set(newMonth);
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(selectionLabel.build());
            root.addChild(cal.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, year, month, selectedDate);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runCalendarDsl, runCalendarExplicit);
}
