#pragma once

#include <chrono>
#include <cstdint>

namespace lumina::net {

/// Per-connection state uWS attaches to each WebSocket (as the `UserData`
/// template argument throughout uWS::WebSocket<SSL, true, UserData>).
/// Default-constructed by uWS itself during the upgrade handshake, then
/// populated by Server::onOpen -- see that function for why `id` starts at
/// 0 here but is assigned a real value there.
///
/// Kept intentionally small: it exists so log lines and backpressure
/// warnings can name a connection, and so a public snapshot (ConnectionInfo,
/// below) can be produced for application code that wants to display live
/// connection info -- e.g. the demo's "Connections" Table. Later phases
/// that need more per-connection application state (e.g. which topics a
/// client subscribes to) extend this struct rather than adding a parallel
/// map keyed by socket pointer.
struct PerSocketData {
    /// Monotonically increasing connection ID, unique for the lifetime of
    /// the process (assigned from Server::nextConnectionId_). 0 is not a
    /// valid assigned ID -- it only appears transiently between uWS
    /// default-constructing this struct and Server::onOpen running.
    std::uint64_t id = 0;

    /// When Server::onOpen assigned `id` -- default-constructed (epoch) for
    /// the same transient window as `id`'s 0.
    std::chrono::system_clock::time_point connectedSince{};

    /// The last viewport width (CSS pixels) this specific connection
    /// reported, via the client's "viewport"/"__client__" message -- see
    /// Server::onMessage's special-cased handling of it and
    /// onViewportChanged(). 0 until the client's first report arrives
    /// (shortly after connecting; see www/index.html's reportViewport()).
    /// Deliberately a plain int, not a lumina::layouts::DeviceClass --
    /// this is the networking layer, which has no business knowing what a
    /// "device class" is; classifying a width into one is an application-
    /// layer concern (see main.cpp).
    int viewportWidth = 0;
};

/// A read-only snapshot of one connection's public info, decoupled from the
/// live `PerSocketData`/socket it was copied from -- see
/// SessionRegistry::snapshot(). Safe to hold onto after the connection
/// closes (e.g. while rendering), unlike a `PerSocketData*`.
struct ConnectionInfo {
    std::uint64_t id = 0;
    std::chrono::system_clock::time_point connectedSince{};
    int viewportWidth = 0;
};

} // namespace lumina::net
