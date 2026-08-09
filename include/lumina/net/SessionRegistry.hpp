#pragma once

#include "lumina/net/PerSocketData.hpp"
#include "lumina/util/Logger.hpp"

#include <uwebsockets/App.h>

#include <mutex>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace lumina::net {

/// Tracks every currently-open WebSocket connection for one Server and
/// broadcasts messages to all of them.
///
/// Templated on `SSL` for the same reason as Server -- `uWS::WebSocket<SSL,
/// true, UserData>` is a different concrete type for the plain and TLS
/// cases, so SessionRegistry<true> and SessionRegistry<false> are two
/// distinct instantiations, each tracking sockets of one concrete type.
///
/// @par Threading
/// Every public method here is only ever called from the uWS event-loop
/// thread: directly from open/message/close/drain handlers in Server, or
/// from work handed to the loop via `Loop::defer` (see
/// Server::broadcastTick). The mutex is defensive insurance against that
/// invariant being broken later, not a substitute for it -- a lock alone
/// would not make it safe to touch a uWS socket from a foreign thread, since
/// the sockets themselves are not thread-safe.
template <bool SSL>
class SessionRegistry {
public:
    /// The concrete WebSocket pointer type this registry tracks --
    /// `uWS::WebSocket<SSL, true, PerSocketData>`.
    using Socket = uWS::WebSocket<SSL, true, PerSocketData>;

    /// Registers a newly-opened connection. Called once from
    /// Server::onOpen, after `ws`'s PerSocketData::id has been assigned.
    /// @param ws  Non-owning pointer; uWS owns the socket's lifetime.
    void add(Socket* ws) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessions_.insert(ws);
    }

    /// Deregisters a connection that has closed. Called once from
    /// Server::onClose. A no-op if `ws` was never added or was already
    /// removed (erase on a missing key is harmless).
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

    /// @return A snapshot of every currently-open connection's public info
    ///         (ConnectionInfo), copied out of each socket's PerSocketData.
    ///         Order is unspecified (iteration order of an unordered_set) --
    ///         a caller that wants a stable display order (e.g. by id, or
    ///         oldest-first) should sort this itself.
    std::vector<ConnectionInfo> snapshot() const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<ConnectionInfo> result;
        result.reserve(sessions_.size());
        for (auto* ws : sessions_) {
            const auto* data = ws->getUserData();
            result.push_back(ConnectionInfo{data->id, data->connectedSince, data->viewportWidth});
        }
        return result;
    }

    /// Sends `message` to exactly the connection identified by
    /// `connectionId`, if it's still open -- the personalized counterpart
    /// to broadcast(). Used for per-connection patches (see
    /// Server::sendPatchesTo), where different connections may be looking
    /// at different content (e.g. a different Responsive breakpoint) and
    /// so cannot all receive the same message.
    /// @return Whether a matching open connection was found and sent to.
    ///         `false` is not an error -- the connection may have closed
    ///         between when a caller decided to send and when this runs.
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
            return true;
        }
        return false;
    }

    /// Sends `message` as a WebSocket text frame to every open connection.
    ///
    /// Skips (and logs a warning for) any connection whose outgoing buffer
    /// is already backed up past `kMaxBufferedBytes`, rather than growing
    /// it unbounded for a slow client. This is the single most common way a
    /// naive broadcast loop falls over in production -- one slow reader
    /// otherwise accumulates unbounded memory and can stall writes to
    /// everyone else -- so Phase 0 confronts it from the start instead of
    /// discovering it later under load.
    ///
    /// @param message  The payload to send, e.g. the JSON patch produced by
    ///        Server::broadcastTick. Sent verbatim as OpCode::TEXT.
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
        }
    }

private:
    mutable std::mutex mutex_;
    std::unordered_set<Socket*> sessions_;
};

} // namespace lumina::net
