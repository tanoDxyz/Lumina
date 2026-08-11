#pragma once

#include "lumina/net/PerSocketData.hpp"
#include "lumina/util/Logger.hpp"

#include <uwebsockets/App.h>

#include <cstdint>
#include <mutex>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace lumina::net {

/// Tracks every currently-open WebSocket connection for one Server and
/// broadcasts messages to all of them.
///
/// Templated on `SSL` for the same reason as Server -- `uWS::WebSocket<SSL,
/// true, UserData>` is a distinct type per SSL value, so
/// SessionRegistry<true> and SessionRegistry<false> each track sockets of
/// one concrete type.
///
/// @par Threading
/// Every public method here is only ever called from the uWS event-loop
/// thread (directly from open/message/close/drain handlers, or via
/// `Loop::defer`; see Server::broadcastTick). The mutex is defensive
/// insurance against that invariant breaking, not a substitute for it -- a
/// lock alone doesn't make it safe to touch a uWS socket from another
/// thread.
template <bool SSL>
class SessionRegistry {
public:
    /// The concrete WebSocket pointer type this registry tracks.
    using Socket = uWS::WebSocket<SSL, true, PerSocketData>;

    /// Registers a newly-opened connection. Called once from
    /// Server::onOpen, after `ws`'s PerSocketData::id is assigned.
    /// @param ws  Non-owning pointer; uWS owns the socket's lifetime.
    void add(Socket* ws) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.insert(ws);
    }

    /// Deregisters a closed connection. Called once from Server::onClose.
    /// A no-op if `ws` was never added or already removed.
    /// @param ws  The socket to stop tracking. Not dereferenced here.
    void remove(Socket* ws) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.erase(ws);
    }

    /// @return The number of currently-open connections.
    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return sessions_.size();
    }

    /// @return A snapshot of every open connection's public info, copied
    ///         out of each socket's PerSocketData. Order is unspecified --
    ///         sort it yourself for a stable display order.
    std::vector<ConnectionInfo> snapshot() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<ConnectionInfo> result;
        result.reserve(sessions_.size());
        for (auto* ws : sessions_) {
            const auto* data = ws->getUserData();
            result.push_back(ConnectionInfo{
                data->id, data->connectedSince, data->remoteAddress, data->userAgent, data->viewportWidth,
                data->viewportHeight, data->reportedDeviceClass, data->messagesSent, data->bytesSent,
                data->messagesReceived, data->bytesReceived, data->lastMessageAt, data->pageId});
        }
        return result;
    }

    /// @return Messages sent to any connection via broadcast()/sendTo()
    ///         over this registry's lifetime -- a running total that,
    ///         unlike snapshot()'s per-connection counts, survives
    ///         connection close.
    std::uint64_t totalMessagesSent() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return totalMessagesSent_;
    }

    /// @return Total payload bytes sent via broadcast()/sendTo() over this
    ///         registry's lifetime -- same "survives close" reasoning as
    ///         totalMessagesSent().
    std::uint64_t totalBytesSent() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return totalBytesSent_;
    }

    /// Sends `message` to the connection identified by `connectionId`, if
    /// still open -- the personalized counterpart to broadcast(). Used
    /// for per-connection patches (Server::sendPatchesTo) where different
    /// connections may need different content.
    /// @return Whether a matching open connection was found and sent to.
    ///         `false` isn't an error -- the connection may have closed
    ///         between the caller's decision to send and this running.
    bool sendTo(std::uint64_t connectionId, std::string_view message) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto* ws : sessions_) {
            if (ws->getUserData()->id != connectionId) continue;
            if (ws->getBufferedAmount() > (1u << 20)) {
                lumina::util::Logger::instance().warn(
                    "connection {} is backpressured ({} bytes buffered) -- skipping this update",
                    connectionId, ws->getBufferedAmount());
                return false;
            }
            ws->send(message, uWS::OpCode::TEXT);
            ws->getUserData()->messagesSent += 1;
            ws->getUserData()->bytesSent += message.size();
            totalMessagesSent_ += 1;
            totalBytesSent_ += message.size();
            return true;
        }
        return false;
    }

    /// Sends `message` as a WebSocket text frame to every open connection.
    ///
    /// Skips (and warns for) any connection whose outgoing buffer already
    /// exceeds `kMaxBufferedBytes`, rather than growing it unbounded for a
    /// slow client -- one slow reader shouldn't be able to stall or OOM
    /// everyone else.
    ///
    /// @param message  The payload to send, e.g. Server::broadcastTick's
    ///        JSON patch. Sent verbatim as OpCode::TEXT.
    void broadcast(std::string_view message) {
        constexpr unsigned int kMaxBufferedBytes = 1u << 20; // 1 MiB per connection

        std::lock_guard<std::mutex> lock(mutex_);
        for (auto* ws : sessions_) {
            if (ws->getBufferedAmount() > kMaxBufferedBytes) {
                lumina::util::Logger::instance().warn(
                    "connection {} is backpressured ({} bytes buffered) -- skipping this tick",
                    ws->getUserData()->id, ws->getBufferedAmount());
                continue;
            }
            ws->send(message, uWS::OpCode::TEXT);
            ws->getUserData()->messagesSent += 1;
            ws->getUserData()->bytesSent += message.size();
            totalMessagesSent_ += 1;
            totalBytesSent_ += message.size();
        }
    }

private:
    mutable std::mutex mutex_;
    std::unordered_set<Socket*> sessions_;
    /// Lifetime totals across every send this registry has done,
    /// including connections that have since closed -- can't be
    /// reconstructed from sessions_ alone.
    std::uint64_t totalMessagesSent_ = 0;
    std::uint64_t totalBytesSent_ = 0;
};

} // namespace lumina::net
