//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_STATE_H
#define PROJECT_STATE_H
#include <functional>
#include <mutex>
#include <utility>
#include <vector>

namespace lumina::core {
    // A single reactive value: holds a T, and notifies every subscriber
    // with the new value whenever it changes. This is the reactive
    // primitive the rest of Lumina's core is meant to build on -- an event
    // handler mutates a State<T>, State<T> notifies whoever is watching it,
    // and that subscriber is what actually pushes an update out to
    // clients (see Server::broadcastText and how it's wired to a
    // State<int> in main.cpp's runServer()).
    //
    // "Whenever it changes" is enforced, not just documented: set() skips
    // storing/notifying entirely when the new value equals the current
    // one, for any T with an operator== -- see set()'s doc comment for
    // why, and for what happens with a T that has no operator== at all
    // (FormState, in the current demo).
    //
    // Header-only, like any class template -- there's no State.cpp.
    //
    // @par Threading
    // get()/set()/update()/subscribe() are all mutex-protected and safe to
    // call from any thread. Subscriber callbacks, however, run
    // SYNCHRONOUSLY on whichever thread called set()/update() -- State
    // itself has no opinion on threading beyond protecting its own value
    // and subscriber list. If a subscriber touches something thread-
    // confined (e.g. a uWS socket via Server::broadcastText), the caller of
    // set()/update() is responsible for already being on the right thread
    // -- in the current wiring, that's guaranteed because event handlers
    // only ever run from Server::onMessage, which is itself always called
    // on the uWS event-loop thread.
    template <typename T>
    class State {
        public:
            // Called with the new value after every set()/update(). Runs
            // synchronously on the thread that triggered the change -- see
            // the threading note above.
            using Subscriber = std::function<void(const T&)>;

            explicit State(T initialValue = T{}) : value(std::move(initialValue)) {}

            // Returns a copy of the current value. A copy, not a reference,
            // is returned deliberately: a reference could be invalidated by
            // a concurrent set() the instant the lock is released, so there
            // would be no safe way to use it.
            T get() const {
                std::lock_guard<std::mutex> lock(mutex);
                return value;
            }

            // Replaces the value and notifies every subscriber, in the
            // order they were registered, with the new value. Subscribers
            // are copied out and invoked after the lock is released, so a
            // subscriber is free to call get()/set()/subscribe() on this
            // same State without deadlocking.
            //
            // Skips both the store and the notification entirely when
            // `newValue == value` -- for types with an operator== to
            // compare with at all; see the `if constexpr` below. Matters
            // more than it might look: every subscriber here ultimately
            // triggers a full page rebuild + diff + broadcast per open
            // connection (see main.cpp's renderAll()), so a handler that
            // sets a value back to what it already was -- clicking the
            // theme that's already active, removing from an already-empty
            // list -- would otherwise pay that full cost for a change the
            // diff engine was always going to find empty anyway. Types
            // without operator== (FormState, in the current demo) can't
            // be compared, so the `if constexpr` branch doesn't exist for
            // them at all -- they keep the original always-notify
            // behavior, exactly as before this existed.
            void set(T newValue) {
                T snapshot;
                std::vector<Subscriber> toNotify;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    if constexpr (requires(const T& a, const T& b) { a == b; }) {
                        if (value == newValue) {
                            return;
                        }
                    }
                    value = std::move(newValue);
                    snapshot = value;
                    toNotify = subscribers;
                }
                for (const auto& subscriber : toNotify) {
                    subscriber(snapshot);
                }
            }

            // Convenience for the common "new value depends on the old
            // one" case, e.g. `count.update([](int v) { return v + 1; });`.
            // `mutator` is called with the current value while the lock is
            // held (so it must not itself call back into this State), and
            // its result is passed to set() -- so subscribers still fire
            // exactly as they would from a direct set() call.
            template <typename Fn>
            void update(Fn&& mutator) {
                T newValue;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    newValue = mutator(value);
                }
                set(std::move(newValue));
            }

            // Registers `subscriber` to be called on every future
            // set()/update(). Does not call it immediately with the
            // current value -- callers that need the initial value should
            // read it via get() themselves before or after subscribing.
            void subscribe(Subscriber subscriber) {
                std::lock_guard<std::mutex> lock(mutex);
                subscribers.push_back(std::move(subscriber));
            }

        private:
            mutable std::mutex mutex;
            T value;
            std::vector<Subscriber> subscribers;
    };
} // core
// lumina

#endif //PROJECT_STATE_H
