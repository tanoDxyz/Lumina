#include "lumina/net/TickBroadcaster.hpp"

namespace lumina::net {

TickBroadcaster::TickBroadcaster(std::chrono::milliseconds interval, TickFn onTick)
    : interval_(interval), onTick_(std::move(onTick)) {}

TickBroadcaster::~TickBroadcaster() {
    stop();
}

void TickBroadcaster::start() {
    if (running_.exchange(true)) return; // already running
    thread_ = std::thread(&TickBroadcaster::run, this);
}

void TickBroadcaster::stop() {
    if (!running_.exchange(false)) return; // wasn't running
    cv_.notify_all();
    if (thread_.joinable()) thread_.join();
}

void TickBroadcaster::run() {
    std::unique_lock<std::mutex> lock(mutex_);
    while (running_.load()) {
        const bool stopped = cv_.wait_for(lock, interval_, [this] { return !running_.load(); });
        if (stopped) break;
        onTick_(++counter_);
    }
}

} // namespace lumina::net
