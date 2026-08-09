//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_EVENTBINDING_H
#define PROJECT_EVENTBINDING_H
#include "lumina/core/EventRouter.h"

namespace lumina::core {
    namespace detail {
        // The EventRouter a widget's optional .on()-style method (see
        // Button::on(), and the same shape on every other interactive
        // widget) registers into. Deliberately a plain global, not a
        // scoped/stacked context the way BuilderScope is for tree-
        // building: tree-building genuinely nests (a Row inside a Row's
        // own body), but there is only ever one "current" EventRouter for
        // the lifetime of a running Lumina process -- see Server's
        // constructor, which sets this once and never unsets it, since
        // there's nothing to restore afterward the way BuilderScope
        // restores an outer parent on scope exit.
        inline EventRouter*& currentEventRouter() {
            static EventRouter* router = nullptr;
            return router;
        }
    } // namespace detail

    // Called once by Server's constructor -- application code registers
    // handlers via a widget's own .on() (or server.events().on()
    // directly, still fully supported), never this.
    inline void setCurrentEventRouter(EventRouter& router) {
        detail::currentEventRouter() = &router;
    }

    // Clears whatever router is current, so a later .on() call becomes a
    // no-op again until something calls setCurrentEventRouter() again.
    // Production code never needs this -- a Server's own EventRouter
    // lives for the whole process, there's nothing to "unset" once it's
    // running. This exists for tests: a test that constructs its own
    // short-lived EventRouter and calls setCurrentEventRouter() on it
    // must call this before that router goes out of scope, or the global
    // pointer left behind would dangle and could be dereferenced by an
    // unrelated, later test running in the same process (Catch2 runs
    // test cases in one process, in randomized order by default).
    inline void clearCurrentEventRouter() {
        detail::currentEventRouter() = nullptr;
    }

    // Registers `handler` for (targetId, eventName) with whatever
    // EventRouter is current, or does nothing if no Server has been
    // constructed yet -- what makes a widget's .on() a safe no-op rather
    // than a crash in a standalone/test context with no Server at all
    // (see e.g. WidgetSmokeTests.cpp, which builds widgets without ever
    // constructing a Server).
    //
    // Re-registering the same (targetId, eventName) simply replaces the
    // previous handler (see EventRouter::on()) -- harmless given a
    // widget's .on() call re-runs on every render, the same "cheap to
    // just redo" tradeoff every other rebuild-from-scratch step in Lumina
    // already makes.
    inline void registerHandlerWithCurrentEventRouter(
        const std::string& targetId, const std::string& eventName, EventRouter::Handler handler) {
        if (auto* router = detail::currentEventRouter()) {
            router->on(targetId, eventName, std::move(handler));
        }
    }
} // namespace lumina::core

#endif //PROJECT_EVENTBINDING_H
