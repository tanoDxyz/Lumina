//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_CALENDAR_H
#define PROJECT_CALENDAR_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A full month-grid date view -- day cells in a 7-column-wide table,
    // leading/trailing days from the neighboring months filled in (grayed
    // out, non-interactive) so every row is a complete week, month
    // navigation via a header with prev/next arrows. Not a text-field
    // popup like DatePicker (that one delegates entirely to the browser's
    // native `<input type="date">`, with no date math of its own to
    // reuse) -- this widget owns its own month-grid math via `<chrono>`'s
    // calendar types (std::chrono::year_month_day/year_month_day_last/
    // weekday), the same standard-library facility that exists precisely
    // so nobody hand-rolls leap-year/days-in-month arithmetic themselves.
    //
    // Dates are plain ISO-8601 strings ("YYYY-MM-DD") everywhere in this
    // class's own public API -- selection, "has events" marking, and
    // what onSelect() reports -- same convention DatePicker's own
    // value/min/max already use, so an app converting to/from a real
    // date type does that once at its own edges, not per widget.
    class Calendar {
        public:
            // `year`/`month` (1-12) pick which month is displayed --
            // caller-owned, like everything else in this catalog; there
            // is no "today" this widget assumes on its own (a C++ server
            // process has no reliable notion of the *browser's* time
            // zone), which is also why `today` below is opt-in rather
            // than defaulted from the server's own clock.
            Calendar(std::string id, int year, int month);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Calendar();

            // Highlights one date as selected, if it falls within the
            // displayed month -- a selected date outside it is a normal,
            // silently-ignored state (the same "not an error" stance
            // Chart's out-of-range labels take), since navigating months
            // without losing the caller's selection is the whole point.
            Calendar& setSelectedDate(std::string isoDate) { selectedDate = std::move(isoDate); return *this; }

            // Highlights one date as "today" -- distinct from selection,
            // so both can be visible (and different) at once. Empty (the
            // default) shows no "today" marker at all.
            Calendar& setToday(std::string isoDate) { today = std::move(isoDate); return *this; }

            // Dates that get a small "has events" dot -- not necessarily
            // sorted, not necessarily within the displayed month (any
            // outside it are simply never drawn, same "not an error"
            // stance as an out-of-range selectedDate).
            Calendar& setEventDates(std::vector<std::string> isoDates) { eventDates = std::move(isoDates); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a day *within the displayed month* is clicked
            // (leading/trailing days from neighboring months are
            // rendered inert -- see this class's own top comment); value
            // is that day's full ISO date.
            Calendar& onSelect(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "click", std::move(handler));
                return *this;
            }

            // Fired when the header's prev/next arrow is clicked; value
            // is the new "YYYY-MM" to display -- month/year rollover
            // (December -> January, decrementing the year) is computed
            // here via <chrono>, not left for application code to get
            // wrong by hand.
            Calendar& onNavigate(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-nav", "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            int year;
            int month;
            std::string selectedDate;
            std::string today;
            std::vector<std::string> eventDates;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_CALENDAR_H
