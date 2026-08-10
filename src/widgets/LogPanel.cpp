//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/LogPanel.h"

#include "lumina/core/Builder.h"
#include "lumina/core/EventBinding.h"
#include "lumina/widgets/ListView.h"

#include <algorithm>
#include <exception>
#include <optional>
#include <utility>
#include <vector>

namespace lumina::widgets {
    namespace {
        // Fixed literals, same values (and same "no Theme dependency"
        // reasoning) as Chart.cpp's own defaultSeriesColor() amber/red
        // entries -- kept visually consistent with the rest of this
        // catalog's status-color language rather than picked fresh here.
        const lumina::style::Color kWarnColor = lumina::style::Color::rgb(0xee, 0xae, 0x5c);
        const lumina::style::Color kErrorColor = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);
    } // namespace

    LogPanel::LogPanel(std::string id, std::size_t capacity, float rowHeightPx, float viewportHeightPx)
        : panelId(std::move(id)), windowCapacity(std::max<std::size_t>(1, capacity)),
          rowHeightPx(rowHeightPx), viewportHeightPx(viewportHeightPx) {
        // Set once here, not re-asserted per row -- real CSS inherits
        // font-family/font-size down the tree for free (see Style.h's own
        // note on this), so every row below only ever sets textColor.
        visualStyle.fontFamily = "ui-monospace, SFMono-Regular, Menlo, Consolas, monospace";
        visualStyle.fontSize = 12.5f;
    }

    LogPanel::~LogPanel() {
        lumina::core::registerWithCurrentParent(build());
    }

    LogPanel& LogPanel::push(std::string text, Level level) {
        lines.push_back(Entry{std::move(text), level});
        if (lines.size() > windowCapacity) {
            lines.pop_front();
        }
        // Only recompute when already stuck -- a reader who's scrolled
        // away from the bottom keeps their own position untouched (see
        // this method's own @warning for the one case that doesn't hold
        // perfectly: capacity-eviction while paused).
        if (stickToBottom) {
            scrollOffset = maxScrollOffset();
        }
        return *this;
    }

    LogPanel& LogPanel::reportScroll(float offsetPx) {
        scrollOffset = offsetPx;
        // Within half a row of the true bottom counts as "at the
        // bottom" -- an exact equality check would routinely miss due to
        // the client's own scrollTop rounding to whole pixels while
        // maxScrollOffset() is computed in floating point.
        stickToBottom = offsetPx >= maxScrollOffset() - rowHeightPx * 0.5f;
        return *this;
    }

    float LogPanel::maxScrollOffset() const {
        return std::max(0.0f, static_cast<float>(lines.size()) * rowHeightPx - viewportHeightPx);
    }

    lumina::core::VNode LogPanel::build() const {
        // Self-registers this panel's own scroll handling -- see this
        // method's own doc comment (LogPanel.h) for why doing it here,
        // unconditionally, on every call is both correct (harmless no-op
        // before a Server exists, real registration on every call after)
        // and consistent with Button::onClick()'s own "cheap to just
        // redo" precedent.
        //
        // const_cast, not a `mutable` scrollOffset/stickToBottom: the
        // object this method runs on is never actually const (`build()`
        // being a const *method* doesn't make the LogPanel instance
        // itself const -- see e.g. live_log_example.cpp's `log`, a plain
        // mutable local), so casting the constness back off `this` here
        // is well-defined, not undefined behavior. The alternative --
        // marking those two fields `mutable` so reportScroll() itself
        // could be `const` -- was rejected because it would force
        // reportScroll()'s return type from `LogPanel&` to `const
        // LogPanel&` (an object reached through a const method can't
        // hand back a non-const reference to itself), breaking the same
        // fluent-chaining shape every other setter in this catalog uses,
        // for the sake of avoiding one well-contained const_cast.
        lumina::core::registerHandlerWithCurrentEventRouter(
            panelId, "scroll", [this](const std::string& value) {
                try {
                    const_cast<LogPanel*>(this)->reportScroll(std::stof(value));
                } catch (const std::exception&) {
                    // A malformed scroll value is a normal, safely-
                    // ignored outcome -- same stance every other numeric
                    // client-reported value takes in this codebase (see
                    // e.g. Server::onMessage's viewport-width parsing).
                }
            });

        // Snapshotted into the closure by value: ItemBuilder is called
        // back later, from inside detail::buildListView() below, once per
        // currently-visible row -- it needs its own stable copy of
        // `lines` rather than a reference into this object, the same
        // reasoning chart_example.cpp's own per-render snapshots follow.
        std::vector<Entry> snapshot(lines.begin(), lines.end());
        const std::string rowIdPrefix = panelId + "-row-";

        ListView::ItemBuilder itemBuilder = [snapshot, rowIdPrefix](int index) -> lumina::core::VNode {
            const Entry& entry = snapshot[static_cast<std::size_t>(index)];

            std::string colorCss;
            std::string prefix;
            switch (entry.level) {
                case Level::Warn:
                    colorCss = "color:" + kWarnColor.toCss() + ";";
                    prefix = "[WARN] ";
                    break;
                case Level::Error:
                    colorCss = "color:" + kErrorColor.toCss() + ";";
                    prefix = "[ERROR] ";
                    break;
                case Level::Info:
                default:
                    break;
            }

            const std::string rowId = rowIdPrefix + std::to_string(index);
            // white-space:pre so leading/repeated spaces in log text
            // (indentation, aligned columns) survive instead of
            // collapsing the way normal HTML text flow would.
            std::string html = "<div id=\"" + rowId + "\" style=\"white-space:pre;" + colorCss + "\">" +
                                lumina::core::escapeHtml(prefix + entry.text) + "</div>";
            return lumina::core::VNode(rowId, std::move(html));
        };

        // Calls the free function ListView::build() itself delegates to
        // (see ListView.h's own detail::buildListView doc comment) rather
        // than constructing a ListView object -- ListView's destructor
        // unconditionally self-registers with whatever BuilderScope is
        // active, which would double-register here if this build() call
        // is itself running inside one (the normal case -- see this
        // class's own top comment for the expected usage shape).
        //
        // forceScrollTo is only passed while actually sticking to the
        // bottom: a paused reader's real scroll position is left for the
        // browser alone to own, so nothing here fights their own scroll
        // gesture (see reportScroll()'s own doc comment).
        return detail::buildListView(panelId, static_cast<int>(lines.size()), rowHeightPx, viewportHeightPx,
                                      scrollOffset, itemBuilder, visualStyle, customAttributes,
                                      stickToBottom ? std::optional<float>(scrollOffset) : std::nullopt);
    }
} // widgets
// lumina
