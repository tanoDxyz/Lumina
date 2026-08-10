//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Calendar.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <chrono>
#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        namespace chrono = std::chrono;

        std::string isoDate(int y, unsigned m, unsigned d) {
            return std::format("{:04d}-{:02d}-{:02d}", y, m, d);
        }

        std::string isoYearMonth(chrono::year_month ym) {
            return std::format("{:04d}-{:02d}", static_cast<int>(ym.year()), static_cast<unsigned>(ym.month()));
        }

        constexpr const char* kMonthNames[] = {
            "January", "February", "March", "April", "May", "June",
            "July", "August", "September", "October", "November", "December",
        };
        constexpr const char* kDayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    } // namespace

    Calendar::Calendar(std::string id, int year, int month) : id(std::move(id)), year(year), month(month) {}

    Calendar::~Calendar() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Calendar::build() const {
        // All of this month's real "what day of the week does this start
        // on, how many days does it have, what's the neighboring month"
        // math is <chrono> calendar arithmetic -- see this class's own
        // top comment for why that beats hand-rolling leap-year/days-in-
        // month logic (DatePicker has none of its own to reuse; it
        // delegates entirely to the browser's native date input).
        const chrono::year_month ym{chrono::year{year}, chrono::month{static_cast<unsigned>(month)}};
        const chrono::year_month_day_last lastOfMonth = ym / chrono::last;
        const unsigned daysInMonth = static_cast<unsigned>(lastOfMonth.day());

        const chrono::sys_days firstDaySys{ym.year() / ym.month() / chrono::day{1}};
        const unsigned leadingBlanks = chrono::weekday{firstDaySys}.c_encoding(); // 0=Sun..6=Sat

        const chrono::year_month prevYm = ym - chrono::months{1};
        const unsigned prevDaysInMonth = static_cast<unsigned>((prevYm / chrono::last).day());
        const chrono::year_month nextYm = ym + chrono::months{1};

        // Rounded up to a whole number of weeks -- 5 rows for most
        // months, 6 for ones where the 1st falls late enough in the week
        // that the month's own days don't fit in 5. Never padded to a
        // fixed 6 regardless -- an unnecessary blank row is exactly the
        // kind of "technically fine, looks sloppy" detail this class's
        // own doc comment calls out truncation/edge handling for.
        const unsigned totalCells = ((leadingBlanks + daysInMonth + 6) / 7) * 7;
        const unsigned trailingBlanks = totalCells - leadingBlanks - daysInMonth;

        std::string html = "<div id=\"" + id + "\" class=\"lumina-calendar\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";

        // Header: prev/next arrows around "Month Year" -- both arrows
        // report the *destination* month directly (see onNavigate()'s
        // own doc comment), so Dec -> Jan year rollover is never
        // something application code has to get right by hand.
        html += "<div style=\"display:flex;align-items:center;justify-content:space-between;margin-bottom:8px;\">";
        html += "<button type=\"button\" value=\"" + isoYearMonth(prevYm) +
                "\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                "-nav\" style=\"border:none;background:none;cursor:pointer;color:inherit;font:inherit;"
                "font-size:1rem;padding:4px 8px;\">&#8249;</button>";
        html += "<span style=\"font-weight:600;\">" + std::string(kMonthNames[month - 1]) + " " +
                std::to_string(year) + "</span>";
        html += "<button type=\"button\" value=\"" + isoYearMonth(nextYm) +
                "\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                "-nav\" style=\"border:none;background:none;cursor:pointer;color:inherit;font:inherit;"
                "font-size:1rem;padding:4px 8px;\">&#8250;</button>";
        html += "</div>";

        html += "<div style=\"display:grid;grid-template-columns:repeat(7,1fr);gap:2px;text-align:center;\">";
        for (const char* dayName : kDayNames) {
            html += "<div style=\"font-size:0.7rem;opacity:0.6;padding:4px 0;\">" + std::string(dayName) + "</div>";
        }

        // Previous month's trailing days -- inert (a plain <div>, not a
        // <button>): clicking "the 28th" when it's grayed out at the
        // start of this grid is ambiguous about which month it means, so
        // this widget doesn't offer it as an action at all rather than
        // guess.
        for (unsigned i = 0; i < leadingBlanks; ++i) {
            const unsigned dayNum = prevDaysInMonth - leadingBlanks + 1 + i;
            html += "<div style=\"padding:6px 0;opacity:0.3;\">" + std::to_string(dayNum) + "</div>";
        }

        for (unsigned d = 1; d <= daysInMonth; ++d) {
            const std::string iso = isoDate(year, static_cast<unsigned>(month), d);
            const bool isSelected = !selectedDate.empty() && iso == selectedDate;
            const bool isToday = !today.empty() && iso == today;
            const bool hasEvent = std::find(eventDates.begin(), eventDates.end(), iso) != eventDates.end();

            std::string cellStyle =
                "padding:6px 0;cursor:pointer;border:none;font:inherit;position:relative;"
                "border-radius:6px;background:none;color:inherit;width:100%;";
            if (isSelected) {
                cellStyle += "background:var(--lumina-primary);color:var(--lumina-bg);font-weight:600;";
            } else if (isToday) {
                cellStyle += "font-weight:600;box-shadow:inset 0 0 0 1.5px currentColor;";
            }

            html += "<button type=\"button\" value=\"" + iso + "\" data-lumina-event=\"click\" "
                    "data-lumina-target=\"" +
                    id + "\" style=\"" + cellStyle + "\">" + std::to_string(d);
            if (hasEvent) {
                html += "<span style=\"position:absolute;bottom:2px;left:50%;transform:translateX(-50%);"
                        "width:4px;height:4px;border-radius:50%;background:currentColor;\"></span>";
            }
            html += "</button>";
        }

        // Next month's leading days -- inert, same reasoning as the
        // previous month's trailing ones above.
        for (unsigned i = 1; i <= trailingBlanks; ++i) {
            html += "<div style=\"padding:6px 0;opacity:0.3;\">" + std::to_string(i) + "</div>";
        }

        html += "</div></div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
