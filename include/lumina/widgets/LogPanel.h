//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_LOGPANEL_H
#define PROJECT_LOGPANEL_H
#include <cstddef>
#include <deque>
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // An append-only, auto-scrolling log/console feed. Same rolling-window
    // shape LiveChart established, applied to text lines instead of chart
    // points. Composes ListView for virtualization; LogPanel's own job is
    // just the "live feed" behavior on top: capped history, and sticking
    // to the bottom as new lines arrive unless the reader has scrolled up.
    //
    // Typical wiring (see live_log_example.cpp for the full version):
    //
    //   LogPanel log("app-log", /*capacity=*/500, 18.0f, 240.0f);
    //   // ...from wherever log lines actually originate:
    //   log.push("connection 7 opened", LogPanel::Level::Info);
    //
    // Scroll reporting (see reportScroll()) is wired internally -- nothing
    // to hand-register, see build()'s own doc comment.
    class LogPanel {
        public:
            enum class Level { Info, Warn, Error };

            // `capacity` is the rolling window size -- push() past
            // capacity evicts the oldest line rather than growing
            // forever. Clamped to at least 1.
            //
            // `rowHeightPx`/`viewportHeightPx` are handed straight
            // through to the internal ListView -- see its own
            // constructor and class doc comment for what they control.
            LogPanel(std::string id, std::size_t capacity, float rowHeightPx, float viewportHeightPx);

            // See Chart::~Chart() -- same builder-DSL auto-attach
            // mechanism. In practice a LogPanel is a long-lived object
            // referenced by an app's build lambda, not a per-render
            // temporary, so this fires once at process exit and is
            // harmless rather than load-bearing.
            ~LogPanel();

            // Appends one line, evicting the oldest once past `capacity`.
            // If the reader hasn't scrolled away from the bottom (see
            // reportScroll()), the view stays pinned to the newest line;
            // otherwise their scroll position is left untouched.
            //
            // @warning If the reader is scrolled up while pushes keep
            // arriving past `capacity`, the lines under their fixed
            // scroll position keep changing as the window evicts -- a
            // known tradeoff of a capped ring buffer. Reading history is
            // expected to be a brief pause, not indefinite.
            LogPanel& push(std::string text, Level level = Level::Info);

            // Reports the reader's current scroll offset (px, same units
            // as ListView's setScrollOffset()) and updates whether new
            // pushes should auto-scroll. Application code doesn't need to
            // call this directly -- build() registers it against this
            // panel's "scroll" event automatically. Left public for
            // callers driving scroll position programmatically, and for
            // tests calling it directly instead of through a fake
            // EventRouter dispatch.
            LogPanel& reportScroll(float offsetPx);

            // This widget's own id -- also what build() registers its
            // internal "scroll" handler against. LogPanel composes
            // exactly one ListView internally, so there's exactly one id.
            //
            // @warning build() re-registers its "scroll" handler for this
            // id on every render, so application code should not also
            // register its own handler for (id(), "scroll") -- whichever
            // registers last wins (see EventRouter::on()), so an
            // app-level handler would eventually get silently replaced.
            const std::string& id() const { return panelId; }

            std::size_t size() const { return lines.size(); }
            std::size_t capacity() const { return windowCapacity; }
            bool isStickingToBottom() const { return stickToBottom; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Besides rendering, also (re-)registers this panel's own
            // "scroll" handler with whatever EventRouter is current, via
            // the same registerHandlerWithCurrentEventRouter() mechanism
            // Button::onClick() uses. A LogPanel's scroll handling always
            // just means "update stickToBottom", so there's no handler
            // for an app to supply. Safe to call before a Server exists
            // (a harmless no-op then), so registering unconditionally on
            // every build() call is correct and cheap to just redo.
            lumina::core::VNode build() const;

        private:
            struct Entry {
                std::string text;
                Level level;
            };

            // Highest valid scrollOffset for the current line count --
            // computed server-side since itemCount/rowHeightPx/
            // viewportHeightPx are already known here, nothing to
            // round-trip from the client.
            float maxScrollOffset() const;

            std::string panelId;
            std::size_t windowCapacity;
            float rowHeightPx;
            float viewportHeightPx;
            std::deque<Entry> lines;
            float scrollOffset = 0.0f;
            bool stickToBottom = true;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_LOGPANEL_H
