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
    // registered.
    //
    // Server-side half of the data-lumina-event wiring: the client
    // reports `{"event": eventName, "target": id}` over the WebSocket,
    // Server::onMessage parses it and hands (target, event) to
    // dispatch(). Pattern: dispatch -> handler mutates a State<T> ->
    // the State's subscriber pushes the change to clients.
    //
    // Not thread-safe: on() and dispatch() are both expected to run on
    // a single thread (the event-loop thread).
    class EventRouter {
        public:
            // Receives whatever the client reported as `value` alongside
            // the event -- checkbox checked-state, slider/number
            // position, text content, selected value, etc. Empty string
            // for widgets that don't report one (e.g. a Button click).
            using Handler = std::function<void(const std::string& value)>;

            // Registers `handler` to run whenever `eventName` is reported
            // for `targetId`. Registering the same pair again replaces
            // the previous handler.
            void on(std::string targetId, std::string eventName, Handler handler);

            // Looks up and invokes the handler for (targetId, eventName),
            // if any, passing it `value`. A handler that throws is
            // caught and logged, not propagated.
            // @return Whether a handler was found and invoked. `false`
            //         isn't an error -- an event for an unregistered
            //         target/name is an expected, safely-ignored outcome
            //         from an untrusted client.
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
