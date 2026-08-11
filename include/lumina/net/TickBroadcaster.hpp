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
/// Woken by a condition variable rather than plain `sleep_for`, so stop()
/// returns promptly instead of waiting out the rest of the interval --
/// keeps Server's shutdown path fast.
///
/// @warning The callback runs ON THIS OBJECT'S BACKGROUND THREAD. It must
/// not touch a uWS socket directly -- Server::onListen wraps it in
/// `loop_->defer(...)` to marshal the work onto the event-loop thread
/// first.
class TickBroadcaster {
public:
    /// Callback invoked once per interval, on the background thread.
    /// @param tickCount  1-based tick count (increments before each call;
    ///        the first call receives 1).
    using TickFn = std::function<void(std::uint64_t tickCount)>;

    /// Constructs the broadcaster without starting it -- call start()
    /// separately (Server does this from onListen, once `loop_` is
    /// ready).
    /// @param interval  Time between ticks. Must be positive; not
    ///        validated here (see ServerConfig::validate).
    /// @param onTick  Callback fired each tick; see TickFn for the
    ///        threading caveat.
    TickBroadcaster(std::chrono::milliseconds interval, TickFn onTick);

    /// Calls stop() if still running, so the background thread is always
    /// joined before destruction.
    ~TickBroadcaster();

    TickBroadcaster(const TickBroadcaster&) = delete;
    TickBroadcaster& operator=(const TickBroadcaster&) = delete;

    /// Spawns the background thread and begins firing `onTick` every
    /// `interval`. A no-op if already running.
    void start();

    /// Signals the background thread to stop and blocks until it joins.
    /// Returns promptly (doesn't wait out the current interval). A no-op
    /// if not running; idempotent either way.
    void stop();

private:
    /// Background thread body: waits up to `interval_` for a stop signal,
    /// firing `onTick_` each time the wait times out instead of being
    /// woken early.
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
