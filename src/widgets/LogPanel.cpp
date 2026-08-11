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
        // Fixed literals, same values as Chart.cpp's defaultSeriesColor()
        // amber/red entries -- kept consistent with the rest of the
        // catalog's status-color language.
        const lumina::style::Color kWarnColor = lumina::style::Color::rgb(0xee, 0xae, 0x5c);
        const lumina::style::Color kErrorColor = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a);
    } // namespace

    LogPanel::LogPanel(std::string id, std::size_t capacity, float rowHeightPx, float viewportHeightPx)
        : panelId(std::move(id)), windowCapacity(std::max<std::size_t>(1, capacity)),
          rowHeightPx(rowHeightPx), viewportHeightPx(viewportHeightPx) {
        // Set once here, not re-asserted per row -- CSS inherits
        // font-family/font-size down the tree for free, so every row
        // below only ever sets textColor.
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
        // Only recompute when already stuck -- a reader scrolled away
        // from the bottom keeps their own position untouched (see the
        // @warning on this method for the exception: capacity-eviction
        // while paused).
        if (stickToBottom) {
            scrollOffset = maxScrollOffset();
        }
        return *this;
    }

    LogPanel& LogPanel::reportScroll(float offsetPx) {
        scrollOffset = offsetPx;
        // Within half a row of the true bottom counts as "at the bottom"
        // -- an exact equality check would routinely miss, since the
        // client's scrollTop rounds to whole pixels while
        // maxScrollOffset() is floating point.
        stickToBottom = offsetPx >= maxScrollOffset() - rowHeightPx * 0.5f;
        return *this;
    }

    float LogPanel::maxScrollOffset() const {
        return std::max(0.0f, static_cast<float>(lines.size()) * rowHeightPx - viewportHeightPx);
    }

    lumina::core::VNode LogPanel::build() const {
        // Self-registers this panel's own scroll handling -- see
        // build()'s doc comment (LogPanel.h) for why doing this
        // unconditionally on every call is correct and cheap to redo.
        //
        // const_cast, not a `mutable` scrollOffset/stickToBottom: the
        // LogPanel instance itself is never actually const here (`build()`
        // being a const method doesn't make the object const), so this
        // cast is well-defined. Marking those fields `mutable` instead was
        // rejected because it would force reportScroll()'s return type
        // from `LogPanel&` to `const LogPanel&`, breaking the fluent-
        // chaining shape every other setter in this catalog uses.
        lumina::core::registerHandlerWithCurrentEventRouter(
            panelId, "scroll", [this](const std::string& value) {
                try {
                    const_cast<LogPanel*>(this)->reportScroll(std::stof(value));
                } catch (const std::exception&) {
                    // A malformed scroll value is safely ignored, same
                    // stance other numeric client-reported values take
                    // (see Server::onMessage's viewport-width parsing).
                }
            });

        // Snapshotted into the closure by value: ItemBuilder is called
        // back later, from inside detail::buildListView() below, once per
        // visible row -- it needs its own stable copy of `lines`, not a
        // reference into this object.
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
            // white-space:pre so leading/repeated spaces (indentation,
            // aligned columns) survive instead of collapsing.
            std::string html = "<div id=\"" + rowId + "\" style=\"white-space:pre;" + colorCss + "\">" +
                                lumina::core::escapeHtml(prefix + entry.text) + "</div>";
            return lumina::core::VNode(rowId, std::move(html));
        };

        // Calls the free function ListView::build() itself delegates to,
        // rather than constructing a ListView object -- ListView's
        // destructor unconditionally self-registers with the active
        // BuilderScope, which would double-register here since this
        // build() call normally runs inside one already.
        //
        // forceScrollTo is only passed while actually sticking to the
        // bottom: a paused reader's real scroll position is left for the
        // browser alone to own, so nothing here fights their scroll
        // gesture (see reportScroll()).
        return detail::buildListView(panelId, static_cast<int>(lines.size()), rowHeightPx, viewportHeightPx,
                                      scrollOffset, itemBuilder, visualStyle, customAttributes,
                                      stickToBottom ? std::optional<float>(scrollOffset) : std::nullopt);
    }
} // widgets
// lumina
