//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_EVENTROUTER_H
#define PROJECT_EVENTROUTER_H
#include <functional>
#include <string>
#include <unordered_map>

namespace lumina::core {
    // Maps a (target element id, event name) pair to a handler, and
    // dispatches incoming client events to whichever handler is
    // registered for them.
    //
    // This is the server-side half of the data-lumina-event wiring already
    // present on Button/Picker: the client reports
    // `{"event": eventName, "target": id}` over the WebSocket whenever a
    // tagged element fires that event (see www/index.html), Server::onMessage
    // parses that payload, and hands (target, event) to dispatch() here to
    // decide what it actually means. The framework-level pattern is:
    // event router dispatches -> handler mutates a State<T> -> the State's
    // subscriber pushes the new value out to clients. See runServer() in
    // main.cpp for a full example of that chain.
    //
    // Deliberately not thread-safe: like everything else Server touches
    // per-message, both on() (registered once at startup, before run()) and
    // dispatch() (called from Server::onMessage) are expected to run on a
    // single thread -- the event-loop thread, once the server is running.
    class EventRouter {
        public:
            // Receives whatever the client reported as `value` alongside
            // the event (see www/index.html's send logic) -- the reported
            // checkbox checked-state, slider/number position, text input
            // content, selected radio/picker value, etc. Empty string for
            // widgets that don't report one (e.g. a plain Button click) --
            // handlers that don't care simply ignore the parameter.
            using Handler = std::function<void(const std::string& value)>;

            // Registers `handler` to run whenever `eventName` is reported
            // for `targetId`. Registering the same (targetId, eventName)
            // pair again replaces the previous handler -- a widget only
            // ever means one thing when a given event fires on it.
            void on(std::string targetId, std::string eventName, Handler handler);

            // Looks up and invokes the handler registered for (targetId,
            // eventName), if any, passing it `value`.
            // @return Whether a handler was found and invoked. `false` is
            //         not an error: a client is not a trusted source, so an
            //         event for an unregistered target/name is an expected,
            //         safely-ignored outcome, not a bug to raise loudly
            //         about -- see Server::onMessage, which just logs it at
            //         debug level.
            bool dispatch(const std::string& targetId, const std::string& eventName,
                          const std::string& value) const;

        private:
            struct Key {
                std::string targetId;
                std::string eventName;
                bool operator==(const Key&) const = default;
            };
            struct KeyHash {
                std::size_t operator()(const Key& key) const noexcept;
            };

            std::unordered_map<Key, Handler, KeyHash> handlers;
    };
} // core
// lumina

#endif //PROJECT_EVENTROUTER_H
