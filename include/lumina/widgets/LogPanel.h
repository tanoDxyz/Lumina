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
    // An append-only, auto-scrolling log/console feed. Same "rolling
    // window mutated in place" shape LiveChart established (see its own
    // doc comment) applied to text lines instead of chart points, and
    // composes ListView for the actual virtualization rather than
    // reimplementing it -- LogPanel's own job is entirely the "this is a
    // *live* feed" behavior on top: capped history, and sticking to the
    // bottom as new lines arrive unless the reader has deliberately
    // scrolled up to read something older.
    //
    // Typical wiring (see live_log_example.cpp for the full version):
    //
    //   LogPanel log("app-log", /*capacity=*/500, 18.0f, 240.0f);
    //   // ...from wherever log lines actually originate:
    //   log.push("connection 7 opened", LogPanel::Level::Info);
    //
    // That's it -- scroll reporting (see reportScroll()'s own doc
    // comment) is wired internally, the same "just works, nothing to
    // hand-register" bar Button::onClick() sets, just reached by a
    // different mechanism since LogPanel has no per-render app-supplied
    // handler to hang it on -- see build()'s own doc comment.
    class LogPanel {
        public:
            enum class Level { Info, Warn, Error };

            // `capacity` is the rolling window size -- push() past
            // capacity silently evicts the oldest line rather than
            // growing forever, the same stance LiveChart's own window
            // takes (see its doc comment on why that's "a normal state
            // to be in, not an error"). Clamped to at least 1.
            //
            // `rowHeightPx`/`viewportHeightPx` are handed straight
            // through to the internal ListView -- see its own
            // constructor and class doc comment for what they control.
            LogPanel(std::string id, std::size_t capacity, float rowHeightPx, float viewportHeightPx);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism. In practice a LogPanel is a
            // long-lived object referenced by an app's own build lambda
            // (like LiveChart -- see LiveChart.h's own doc comment), not
            // a bare per-render temporary, so this fires once at process
            // exit and is harmless rather than load-bearing.
            ~LogPanel();

            // Appends one line, evicting the oldest once the window
            // would otherwise exceed `capacity`. If the reader hasn't
            // scrolled away from the bottom (see reportScroll()), the
            // view is kept pinned to the newest line; otherwise the
            // reader's current scroll position is left untouched so
            // they can keep reading older history uninterrupted.
            //
            // @warning If the reader is scrolled up *and* pushes keep
            // arriving past `capacity` while they stay there, the lines
            // under their fixed scroll position keep changing underneath
            // them (the window's front keeps evicting) -- a known,
            // disclosed tradeoff of a capped ring buffer, not something
            // this widget attempts to compensate for by shifting their
            // scroll position to track the same logical lines. Reading
            // history is expected to be a brief pause, not indefinite.
            LogPanel& push(std::string text, Level level = Level::Info);

            // Reports the reader's current scroll offset (in px, same
            // units ListView's own setScrollOffset() takes) and updates
            // whether new pushes should auto-scroll. Application code
            // never needs to call this directly -- build() registers it
            // against this panel's own "scroll" event automatically (see
            // build()'s own doc comment). Left public because it's still
            // the right thing to call for a caller that wants to drive
            // the scroll position programmatically (jump to a specific
            // offset outside of a real scroll gesture, say), and because
            // the test suite calls it directly rather than roundtripping
            // through a fake EventRouter dispatch for every case.
            LogPanel& reportScroll(float offsetPx);

            // This widget's own id -- also what build() registers its
            // internal "scroll" handler against (see build()'s own doc
            // comment). LogPanel composes exactly one ListView
            // internally, so there is exactly one id to know about.
            //
            // @warning Since build() re-registers a "scroll" handler for
            // this id on every render, application code should not also
            // register its own handler for (id(), "scroll") -- whichever
            // registers last wins (see EventRouter::on()'s own doc
            // comment), so an app-level handler would eventually get
            // silently replaced by this panel's own the next time it
            // renders.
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
            // "scroll" handler with whatever EventRouter is current --
            // the same registerHandlerWithCurrentEventRouter() mechanism
            // Button::onClick() uses (see EventBinding.h), just called
            // from here instead of from an app-facing .onX(handler): a
            // LogPanel's scroll handling has nothing for a caller to
            // customize (it always just means "update stickToBottom"),
            // so there's no handler for an app to supply in the first
            // place. Safe to call before a Server exists -- see
            // registerHandlerWithCurrentEventRouter()'s own doc comment
            // on why that's a harmless no-op rather than a crash -- which
            // is what makes registering unconditionally on every build()
            // call correct: the very first call (used to seed Server's
            // own constructor, before Server exists yet) no-ops, and
            // every call after that succeeds, the same "cheap to just
            // redo" tradeoff Button's own re-registration-per-render
            // already relies on.
            lumina::core::VNode build() const;

        private:
            struct Entry {
                std::string text;
                Level level;
            };

            // Highest valid scrollOffset for the current line count --
            // the same "how far can this actually scroll" math the
            // client would otherwise have to report back (it doesn't;
            // itemCount/rowHeightPx/viewportHeightPx are already known
            // server-side, so there's nothing to round-trip for this).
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
