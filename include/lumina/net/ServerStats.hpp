#pragma once

#include <chrono>
#include <cstdint>

namespace lumina::net {

/// A snapshot of one Server's own operational health -- the per-server
/// counterpart to ConnectionInfo's per-connection detail (see
/// PerSocketData.hpp). Produced fresh on every Server::stats() call; cheap
/// (just running counters and a subtraction), so nothing here is cached.
///
/// Deliberately just counters and a start time, not a rate or percentile.
/// A rate needs two samples and a time delta, and the caller already knows
/// its own polling interval (see server_stats_example.cpp's
/// `previousStats` diffing) -- baking in an assumed interval here would be
/// silently wrong for a different polling cadence.
struct ServerStats {
    /// Wall-clock time this Server object was constructed -- not "first
    /// connection" or "listen started". Reference point for uptime()
    /// below.
    std::chrono::system_clock::time_point startedAt{};

    /// @return How long this Server has existed -- computed fresh each
    ///         call so it stays current even if this snapshot is held
    ///         onto after being returned.
    std::chrono::system_clock::duration uptime() const {
        return std::chrono::system_clock::now() - startedAt;
    }

    /// Connections open right now -- same as
    /// Server::connections().size(), exposed directly so a caller wanting
    /// only the count skips a full snapshot.
    std::size_t currentConnections = 0;

    /// Every connection ever opened/closed over this Server's lifetime,
    /// including closed ones. `totalConnectionsAccepted -
    /// totalConnectionsClosed` always equals currentConnections, but
    /// currentConnections alone can't distinguish a server with 5
    /// connections total from one that's churned through 5,000.
    std::uint64_t totalConnectionsAccepted = 0;
    std::uint64_t totalConnectionsClosed = 0;

    /// Outbound (server -> client) traffic totals across every
    /// connection, current and past -- see SessionRegistry::
    /// totalMessagesSent()/totalBytesSent(). Payload bytes only, not
    /// WebSocket framing overhead.
    std::uint64_t totalMessagesSent = 0;
    std::uint64_t totalBytesSent = 0;

    /// Inbound (client -> server) traffic totals across every connection,
    /// current and past. Counted before JSON parsing, so a malformed
    /// payload still counts even if it never reaches an EventRouter
    /// handler.
    std::uint64_t totalMessagesReceived = 0;
    std::uint64_t totalBytesReceived = 0;
};

} // namespace lumina::net
