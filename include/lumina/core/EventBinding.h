//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_EVENTBINDING_H
#define PROJECT_EVENTBINDING_H
#include "lumina/core/EventRouter.h"

namespace lumina::core {
    namespace detail {
        // The EventRouter a widget's .on() method (see Button::on())
        // registers into. A plain global, not a stacked context like
        // BuilderScope -- there's only ever one "current" EventRouter for
        // the process's lifetime; Server's constructor sets it once and
        // never unsets it.
        inline EventRouter*& currentEventRouter() {
            static EventRouter* router = nullptr;
            return router;
        }
    } // namespace detail

    // Called once by Server's constructor. Application code registers
    // handlers via a widget's .on() (or server.events().on() directly),
    // never this.
    inline void setCurrentEventRouter(EventRouter& router) {
        detail::currentEventRouter() = &router;
    }

    // Clears the current router, so a later .on() becomes a no-op until
    // setCurrentEventRouter() is called again. Production code doesn't
    // need this. Tests that construct a short-lived EventRouter must call
    // this before it goes out of scope, or the leftover global pointer
    // would dangle and could be dereferenced by a later test (Catch2
    // runs tests in one process).
    inline void clearCurrentEventRouter() {
        detail::currentEventRouter() = nullptr;
    }

    // Registers `handler` for (targetId, eventName) with the current
    // EventRouter, or does nothing if no Server has been constructed yet
    // -- makes a widget's .on() a safe no-op rather than a crash in a
    // standalone/test context with no Server.
    //
    // Re-registering the same (targetId, eventName) simply replaces the
    // previous handler -- harmless since a widget's .on() re-runs on
    // every render.
    inline void registerHandlerWithCurrentEventRouter(
        const std::string& targetId, const std::string& eventName, EventRouter::Handler handler) {
        if (auto* router = detail::currentEventRouter()) {
            router->on(targetId, eventName, std::move(handler));
        }
    }
} // namespace lumina::core

#endif //PROJECT_EVENTBINDING_H
