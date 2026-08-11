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
    // A reactive value: holds a T, notifies subscribers when it changes.
    // A handler mutates a State<T>, it notifies subscribers, and a
    // subscriber pushes the change to clients (see Server::broadcastText).
    //
    // set() skips storing/notifying if the new value equals the old one
    // (requires operator==; types without it always notify).
    //
    // Thread-safe: get/set/update/subscribe all lock internally.
    // Subscriber callbacks run synchronously on the calling thread, so a
    // callback touching something thread-confined (e.g. a socket) needs
    // its caller to already be on the right thread.
    template <typename T>
    class State {
        public:
            // Called with the new value after every set()/update(), on the
            // thread that made the change.
            using Subscriber = std::function<void(const T&)>;

            explicit State(T initialValue = T{}) : value(std::move(initialValue)) {}

            // Returns a copy (not a reference -- a reference could be
            // invalidated by a concurrent set() right after the lock
            // releases).
            T get() const {
                std::lock_guard<std::mutex> lock(mutex);
                return value;
            }

            // Replaces the value and notifies subscribers, in registration
            // order, with the new value. Subscribers are copied out and
            // called after the lock releases, so one can safely call
            // get()/set()/subscribe() on this same State.
            //
            // No-op if the new value equals the current one (for types with
            // operator==) -- avoids a wasted render/diff/broadcast for a
            // change that isn't one.
            void set(T newValue) {
                applyUpdate([&](const T&) -> T { return std::move(newValue); });
            }

            // Reads the current value, computes a new one, and stores it --
            // e.g. `count.update([](int v) { return v + 1; });`. Read and
            // write happen in the same critical section, so two concurrent
            // update() calls can't both compute from the same stale value
            // and silently lose one.
            template <typename Fn>
            void update(Fn&& mutator) {
                applyUpdate(std::forward<Fn>(mutator));
            }

            // Registers `subscriber` for future set()/update() calls.
            // Doesn't fire immediately -- read the current value via get()
            // first if you need it.
            void subscribe(Subscriber subscriber) {
                std::lock_guard<std::mutex> lock(mutex);
                subscribers.push_back(std::move(subscriber));
            }

        private:
            // Shared by set()/update(): computes the new value under the
            // lock, and if it differs, stores it and notifies -- one
            // critical section, so nothing observes a half-applied change.
            // `snapshot` is copied before `value` is overwritten, so a
            // throwing copy leaves `value` untouched instead of updated
            // with no one told.
            template <typename Fn>
            void applyUpdate(Fn&& computeNewValue) {
                T snapshot;
                std::vector<Subscriber> toNotify;
                bool changed = true;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    T newValue = computeNewValue(value);
                    if constexpr (requires(const T& a, const T& b) { a == b; }) {
                        changed = !(value == newValue);
                    }
                    if (changed) {
                        snapshot = newValue;
                        value = std::move(newValue);
                        toNotify = subscribers;
                    }
                }
                if (changed) {
                    for (const auto& subscriber : toNotify) {
                        subscriber(snapshot);
                    }
                }
            }

            mutable std::mutex mutex;
            T value;
            std::vector<Subscriber> subscribers;
    };
} // core
// lumina

#endif //PROJECT_STATE_H
