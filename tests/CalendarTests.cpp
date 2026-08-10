#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Calendar.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

using lumina::core::EventRouter;
using lumina::widgets::Calendar;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };

    std::size_t countOccurrences(const std::string& haystack, const std::string& needle) {
        std::size_t count = 0;
        std::size_t pos = 0;
        while ((pos = haystack.find(needle, pos)) != std::string::npos) {
            ++count;
            pos += needle.size();
        }
        return count;
    }
} // namespace

TEST_CASE("Calendar: build() carries the grid's own id", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    auto node = cal.build();
    CHECK(node.getId() == "cal");
    CHECK(node.getOutput().find("id=\"cal\"") != std::string::npos);
}

TEST_CASE("Calendar: renders exactly one clickable day per day-in-month", "[widgets][calendar]") {
    // August 2026 has 31 days.
    Calendar cal("cal", 2026, 8);
    const std::string html = cal.build().getOutput();
    CHECK(countOccurrences(html, "data-lumina-target=\"cal\"") == 31);
}

TEST_CASE("Calendar: leap-February gets 29 days, computed via <chrono>", "[widgets][calendar]") {
    Calendar cal("cal", 2024, 2);
    const std::string html = cal.build().getOutput();
    CHECK(countOccurrences(html, "data-lumina-target=\"cal\"") == 29);
    // Not 28 -- if the grid math ever stopped consulting <chrono>'s
    // leap-year rule, this is the count that would quietly go wrong.
}

TEST_CASE("Calendar: leading/trailing cells from neighboring months fill complete weeks", "[widgets][calendar]") {
    // August 1 2026 is a Saturday -- 6 leading blanks (Sun..Fri), 31 days,
    // rounds up to 6 full weeks (42 cells), leaving 5 trailing blanks.
    Calendar cal("cal", 2026, 8);
    const std::string html = cal.build().getOutput();
    const std::size_t dayCells = countOccurrences(html, "data-lumina-target=\"cal\"");
    const std::size_t blankCells = countOccurrences(html, "opacity:0.3");
    CHECK(dayCells == 31);
    CHECK(blankCells == 11); // 6 leading + 5 trailing
    CHECK((dayCells + blankCells) % 7 == 0);
}

TEST_CASE("Calendar: neighboring-month cells are inert, not clickable", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    const std::string html = cal.build().getOutput();
    // The grayed-out filler cells must never carry a click target of
    // their own -- see this widget's own doc comment on why guessing
    // which month a "28" at the start of the grid means isn't offered.
    CHECK(html.find("opacity:0.3;\">28</div>") != std::string::npos);
    CHECK(html.find("opacity:0.3;\" data-lumina-event") == std::string::npos);
}

TEST_CASE("Calendar: onNavigate() reports the destination month, rolling the year at Dec/Jan", "[widgets][calendar][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string navigated;
    Calendar("cal", 2026, 12).onNavigate([&](const std::string& v) { navigated = v; });

    scoped.router.dispatch("cal-nav", "click", "2027-01");
    CHECK(navigated == "2027-01");
}

TEST_CASE("Calendar: header's prev/next buttons carry the correctly rolled-over month", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 12);
    const std::string html = cal.build().getOutput();
    CHECK(html.find("value=\"2026-11\"") != std::string::npos); // prev
    CHECK(html.find("value=\"2027-01\"") != std::string::npos); // next
}

TEST_CASE("Calendar: onSelect() fires with the clicked day's full ISO date", "[widgets][calendar][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string selected;
    Calendar("cal", 2026, 8).onSelect([&](const std::string& v) { selected = v; });

    scoped.router.dispatch("cal", "click", "2026-08-15");
    CHECK(selected == "2026-08-15");
}

TEST_CASE("Calendar: setSelectedDate() marks that day, and only that day", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    cal.setSelectedDate("2026-08-15");
    const std::string html = cal.build().getOutput();
    CHECK(html.find("value=\"2026-08-15\" data-lumina-event=\"click\" data-lumina-target=\"cal\" "
                     "style=\"padding:6px 0;cursor:pointer;border:none;font:inherit;position:relative;"
                     "border-radius:6px;background:none;color:inherit;width:100%;background:var(--lumina-primary)") !=
          std::string::npos);
}

TEST_CASE("Calendar: a selected date outside the displayed month is silently ignored", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    cal.setSelectedDate("2026-09-01"); // not in August
    const std::string html = cal.build().getOutput();
    CHECK(html.find("var(--lumina-primary)") == std::string::npos);
}

TEST_CASE("Calendar: setEventDates() marks days with a dot, only within the displayed month", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    cal.setEventDates({"2026-08-03", "2026-08-20", "2026-09-01"});
    const std::string html = cal.build().getOutput();
    CHECK(countOccurrences(html, "border-radius:50%;background:currentColor;") == 2);
}

TEST_CASE("Calendar: setToday() and setSelectedDate() can both be visible at once", "[widgets][calendar]") {
    Calendar cal("cal", 2026, 8);
    cal.setToday("2026-08-10");
    cal.setSelectedDate("2026-08-15");
    const std::string html = cal.build().getOutput();
    CHECK(html.find("box-shadow:inset 0 0 0 1.5px currentColor;") != std::string::npos);
    CHECK(html.find("var(--lumina-primary)") != std::string::npos);
}
