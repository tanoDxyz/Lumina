//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_NOTIFICATIONCENTER_H
#define PROJECT_NOTIFICATIONCENTER_H
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A stacked, auto-dismissing toast/snackbar queue -- same "long-lived
    // object mutated in place" shape LiveChart/LogPanel established (see
    // either one's own doc comment), applied to timed entries instead of
    // a rolling window.
    //
    // @par Why one shared sweep(), not a timer per notification
    // The obvious-looking design is one std::thread (or TickBroadcaster)
    // per notification, each firing once after its own duration to remove
    // itself. That doesn't scale -- N simultaneously-visible toasts would
    // mean N background threads racing to call Server::defer() around the
    // same time, for a job (delete some vector entries, re-render) that's
    // trivially cheap to do all at once. NotificationCenter instead holds
    // no timer of its own at all: application code drives one shared,
    // low-frequency ticker (a single TickBroadcaster is enough -- see
    // notification_example.cpp) that calls sweep() on every tick, which
    // evicts whatever has actually expired by wall-clock comparison. One
    // sweep call is O(current toast count) and correct regardless of how
    // many notifications are outstanding or how their durations overlap.
    //
    // Typical wiring (see notification_example.cpp for the full version):
    //
    //   NotificationCenter toasts("toasts");
    //   // ...from wherever something worth telling the reader happens:
    //   toasts.push("connection restored", NotificationCenter::Level::Success);
    //   // ...one shared, low-frequency ticker (see Server::defer()'s own
    //   // doc comment for the threading contract this relies on):
    //   TickBroadcaster sweeper(std::chrono::milliseconds(500), [&](std::uint64_t) {
    //       server.defer([&] { toasts.sweep(); server.renderAll(buildUi); });
    //   });
    class NotificationCenter {
        public:
            enum class Level { Info, Success, Warn, Error };

            explicit NotificationCenter(std::string id);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism. Unlike LiveChart/LogPanel,
            // NotificationCenter composes no other self-registering
            // widget internally, so (unlike those two) there is no
            // double-registration hazard here even when this destructor
            // fires while a BuilderScope happens to be active.
            ~NotificationCenter();

            // Enqueues one toast, visible until `duration` has elapsed
            // as of whenever sweep() is next called after that point --
            // see this class's own top comment for why eviction is swept
            // rather than timed per-entry.
            NotificationCenter& push(std::string text, Level level = Level::Info,
                                      std::chrono::milliseconds duration = std::chrono::milliseconds(4000));

            // Removes every notification whose duration has elapsed as of
            // `now`. Meant to be driven by one shared, low-frequency
            // timer -- see this class's own top comment.
            NotificationCenter& sweep(
                std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());

            std::size_t size() const { return entries.size(); }
            const std::string& id() const { return panelId; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Each currently-visible toast is a real child VNode (see
            // Table/ListView's own per-row VNodes), keyed by a stable
            // per-push sequence id rather than its position in the
            // stack -- unlike Chart/LiveChart's one-blob-of-SVG approach,
            // toasts genuinely do appear and disappear independently of
            // each other over time, so this is the case a keyed diff
            // actually pays for itself: one expiring toast costs exactly
            // one RemoveChildOp, not a full-container replace.
            lumina::core::VNode build() const;

        private:
            struct Entry {
                std::uint64_t sequenceId;
                std::string text;
                Level level;
                std::chrono::steady_clock::time_point expiresAt;
            };

            std::string panelId;
            std::vector<Entry> entries;
            std::uint64_t nextSequenceId = 0;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_NOTIFICATIONCENTER_H
