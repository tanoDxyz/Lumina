#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>

namespace lumina::net {

/// Runs a periodic callback on its own background thread, on a fixed
/// interval, until stopped.
///
/// Woken by a condition variable rather than a plain `sleep_for`, so stop()
/// returns promptly instead of waiting out the rest of the current
/// interval -- this is what keeps Server's shutdown path fast rather than
/// blocking for up to one tick interval.
///
/// @warning The callback runs ON THIS OBJECT'S BACKGROUND THREAD. It must
/// not touch a uWS socket directly -- see Server::onListen, which wraps the
/// callback in `loop_->defer(...)` to marshal the real work onto the
/// event-loop thread before any socket is touched.
class TickBroadcaster {
public:
    /// Callback invoked once per interval, on the background thread.
    /// @param tickCount  1-based count of ticks fired so far by this
    ///        instance (increments before each call; the first call
    ///        receives 1).
    using TickFn = std::function<void(std::uint64_t tickCount)>;

    /// Constructs the broadcaster without starting it -- call start()
    /// separately once you're ready to receive callbacks (Server does this
    /// from onListen, once the event loop and `loop_` pointer are ready).
    /// @param interval  Time between ticks. Must be positive; not validated
    ///        here (see ServerConfig::validate for the source of truth).
    /// @param onTick  Callback fired on each tick; see TickFn for the
    ///        threading caveat.
    TickBroadcaster(std::chrono::milliseconds interval, TickFn onTick);

    /// Calls stop() if still running, ensuring the background thread is
    /// always joined before this object is destroyed.
    ~TickBroadcaster();

    TickBroadcaster(const TickBroadcaster&) = delete;
    TickBroadcaster& operator=(const TickBroadcaster&) = delete;

    /// Spawns the background thread and begins firing `onTick` every
    /// `interval`. A no-op if already running.
    void start();

    /// Signals the background thread to stop and blocks until it has
    /// joined. Returns promptly (does not wait out the current interval).
    /// A no-op if not running. Safe to call from the destructor or
    /// explicitly beforehand; idempotent either way.
    void stop();

private:
    /// Body of the background thread: waits up to `interval_` for a stop
    /// signal, and fires `onTick_` each time that wait times out instead of
    /// being woken early.
    void run();

    std::chrono::milliseconds interval_;
    TickFn onTick_;
    std::uint64_t counter_ = 0;

    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<bool> running_{false};
};

} // namespace lumina::net
