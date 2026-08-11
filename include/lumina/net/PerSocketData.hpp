#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace lumina::net {

/// Per-connection state uWS attaches to each WebSocket (the `UserData` in
/// uWS::WebSocket<SSL, true, UserData>). Default-constructed by uWS during
/// the upgrade handshake, then populated by Server::onOpen -- see that
/// function for why `id` starts at 0 here but gets a real value there.
///
/// Kept small: exists so log lines/backpressure warnings can name a
/// connection, and so a public snapshot (ConnectionInfo, below) can be
/// produced for application code. Extend this struct for new
/// per-connection state rather than adding a parallel map keyed by socket
/// pointer.
struct PerSocketData {
    /// Monotonically increasing connection ID, unique for the process
    /// lifetime (assigned from Server::nextConnectionId_). 0 only appears
    /// transiently before Server::onOpen runs.
    std::uint64_t id = 0;

    /// When Server::onOpen assigned `id` -- default (epoch) during that
    /// same transient window.
    std::chrono::system_clock::time_point connectedSince{};

    /// This connection's remote IP:port, as uWS reports it, captured once
    /// in Server::onOpen (a socket's remote address never changes
    /// mid-connection). Empty during the same pre-onOpen window as `id`'s
    /// 0.
    std::string remoteAddress;

    /// This connection's `User-Agent` header, captured during the
    /// WebSocket upgrade handshake -- the only point the original HTTP
    /// request is reachable at all (by the time `open` fires, `req` no
    /// longer exists; see Server::configureRoutes()'s custom `upgrade`
    /// handler). Raw and unparsed -- turning it into a browser/OS/device
    /// summary is an application-layer concern.
    std::string userAgent;

    /// The last viewport width/height (CSS pixels) this connection
    /// reported, via the "viewport" message (see Server::onMessage and
    /// onViewportChanged()). Both 0 until the first report arrives.
    /// Deliberately plain ints, not a DeviceClass -- classifying a size is
    /// an application-layer concern. Now a fallback only; see
    /// reportedDeviceClass below.
    int viewportWidth = 0;
    int viewportHeight = 0;

    /// The client's own device classification -- "mobile", "tablet", or
    /// "desktop" -- reported alongside width/height in the same "viewport"
    /// message. Computed client-side from navigator.userAgent plus touch
    /// detection, not guessed from pixel size (a dense phone can overlap a
    /// small tablet's dimensions). Still a plain string, not a
    /// DeviceClass, for the same reason viewportWidth/Height are plain
    /// ints -- lumina::layouts::classifyDevice() turns this (falling back
    /// to width/height if empty) into an actual DeviceClass. Empty until
    /// the first report arrives.
    std::string reportedDeviceClass;

    /// Outbound traffic this connection has received from the server,
    /// updated wherever SessionRegistry calls `ws->send()`. `bytesSent`
    /// counts payload only, not WebSocket framing overhead.
    std::uint64_t messagesSent = 0;
    std::uint64_t bytesSent = 0;

    /// Inbound traffic this connection has sent to the server, updated
    /// once per message in Server::onMessage() -- the one place all
    /// client messages funnel through.
    std::uint64_t messagesReceived = 0;
    std::uint64_t bytesReceived = 0;

    /// When Server::onMessage() last processed a message from this
    /// connection -- epoch until the first one arrives. Lets an
    /// application show "idle for N seconds", same as connectedSince.
    std::chrono::system_clock::time_point lastMessageAt{};

    /// Which reactive page this connection belongs to -- "" for the
    /// default `GET /` page, or the id passed to `Server::registerPage()`
    /// otherwise. Captured from the `?page=<id>` query string on the
    /// `/ws` upgrade request. Server::renderPageAll()/renderPageOn()
    /// filter on this so a re-render for one page never reaches a
    /// connection on another. An unrecognized value just matches no
    /// page's renders -- inert, not an error.
    std::string pageId;
};

/// A read-only snapshot of one connection's public info, decoupled from
/// the live PerSocketData/socket it was copied from (see
/// SessionRegistry::snapshot()). Safe to hold after the connection closes.
struct ConnectionInfo {
    std::uint64_t id = 0;
    std::chrono::system_clock::time_point connectedSince{};
    std::string remoteAddress;
    std::string userAgent;
    int viewportWidth = 0;
    int viewportHeight = 0;
    std::string reportedDeviceClass;
    std::uint64_t messagesSent = 0;
    std::uint64_t bytesSent = 0;
    std::uint64_t messagesReceived = 0;
    std::uint64_t bytesReceived = 0;
    std::chrono::system_clock::time_point lastMessageAt{};
    std::string pageId;
};

} // namespace lumina::net
