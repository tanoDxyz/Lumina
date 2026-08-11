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
    // A full month-grid date view: a 7-column table of day cells, with
    // leading/trailing days from neighboring months grayed out and
    // non-interactive so every row is a complete week, plus a header with
    // prev/next navigation. Unlike DatePicker (which delegates to the
    // browser's native `<input type="date">`), this widget does its own
    // month-grid math via `<chrono>` calendar types.
    //
    // Dates are plain ISO-8601 strings ("YYYY-MM-DD") throughout the
    // public API -- same convention as DatePicker's value/min/max.
    class Calendar {
        public:
            // `year`/`month` (1-12) pick which month is displayed --
            // caller-owned. There's no "today" assumed automatically (a
            // C++ server process has no reliable notion of the browser's
            // time zone), which is why `today` below is opt-in.
            Calendar(std::string id, int year, int month);

            // Auto-attaches to the enclosing builder scope, same as
            // Chart::~Chart().
            ~Calendar();

            // Highlights one date as selected, if it falls within the
            // displayed month -- a selection outside it is silently
            // ignored, so navigating months doesn't lose the selection.
            Calendar& setSelectedDate(std::string isoDate) { selectedDate = std::move(isoDate); return *this; }

            // Highlights one date as "today" -- distinct from selection,
            // so both can show at once. Empty (default) shows no marker.
            Calendar& setToday(std::string isoDate) { today = std::move(isoDate); return *this; }

            // Dates that get a small "has events" dot. Not necessarily
            // sorted; any outside the displayed month are simply not drawn.
            Calendar& setEventDates(std::vector<std::string> isoDates) { eventDates = std::move(isoDates); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a day within the displayed month is clicked
            // (neighboring-month days are inert); value is that day's
            // full ISO date.
            Calendar& onSelect(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "click", std::move(handler));
                return *this;
            }

            // Fired when the header's prev/next arrow is clicked; value
            // is the new "YYYY-MM" to display. Year rollover (Dec -> Jan)
            // is computed here via <chrono>, not left to application code.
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
