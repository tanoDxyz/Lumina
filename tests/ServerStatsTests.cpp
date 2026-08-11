#include "lumina/net/ServerStats.hpp"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <thread>

// ServerStats.hpp itself has no uWS/networking dependency at all -- it's a
// plain data struct plus one derived accessor (uptime()) -- so it's safe to
// unit test directly here, unlike SessionRegistry's own new counters or
// PerSocketData's own new fields (userAgent, remoteAddress, message/byte
// counts), which only get populated by a real uWS upgrade handshake and
// live socket traffic. Those are verified live in the browser instead (see
// server_stats_example.cpp), the same way this catalog already verifies
// the pointer-drag primitive and the WS wire protocol live rather than in
// a unit test -- there's no live socket in this test binary to drive them
// against, deliberately (see tests/CMakeLists.txt's own top comment on why
// this suite stays independent of the network layer entirely).

using lumina::net::ServerStats;

TEST_CASE("ServerStats: a default-constructed instance has every counter at zero",
          "[net][serverstats]") {
    ServerStats stats;
    CHECK(stats.currentConnections == 0);
    CHECK(stats.totalConnectionsAccepted == 0);
    CHECK(stats.totalConnectionsClosed == 0);
    CHECK(stats.totalMessagesSent == 0);
    CHECK(stats.totalBytesSent == 0);
    CHECK(stats.totalMessagesReceived == 0);
    CHECK(stats.totalBytesReceived == 0);
}

TEST_CASE("ServerStats: uptime() reflects elapsed time since startedAt, not a fixed value",
          "[net][serverstats]") {
    ServerStats stats;
    stats.startedAt = std::chrono::system_clock::now() - std::chrono::seconds(30);
    const auto uptime = stats.uptime();
    // Not an exact 30s match -- some real wall-clock time elapses between
    // setting startedAt above and calling uptime() here -- just close
    // enough to confirm it's actually computing an elapsed duration, not
    // returning something fixed (e.g. always 0, or always startedAt
    // itself reinterpreted).
    CHECK(uptime >= std::chrono::seconds(30));
    CHECK(uptime < std::chrono::seconds(35));
}

TEST_CASE("ServerStats: uptime() grows between two calls, proving it's computed fresh each time, "
          "not cached from construction",
          "[net][serverstats]") {
    ServerStats stats;
    stats.startedAt = std::chrono::system_clock::now();
    const auto first = stats.uptime();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    const auto second = stats.uptime();
    CHECK(second > first);
}

TEST_CASE("ServerStats: fields are independently settable via aggregate init, matching how "
          "Server::stats() actually assembles one",
          "[net][serverstats]") {
    // Mirrors Server::stats()'s own designated-initializer construction --
    // a compile-time check, really, that the field set/order/types this
    // test (and Server::stats() itself) both assume still match the
    // struct's own current definition.
    ServerStats stats{
        .startedAt = std::chrono::system_clock::now(),
        .currentConnections = 3,
        .totalConnectionsAccepted = 10,
        .totalConnectionsClosed = 7,
        .totalMessagesSent = 500,
        .totalBytesSent = 128000,
        .totalMessagesReceived = 480,
        .totalBytesReceived = 96000,
    };
    CHECK(stats.currentConnections == 3);
    CHECK(stats.totalConnectionsAccepted == 10);
    CHECK(stats.totalConnectionsClosed == 7);
    CHECK(stats.totalMessagesSent == 500);
    CHECK(stats.totalBytesSent == 128000);
    CHECK(stats.totalMessagesReceived == 480);
    CHECK(stats.totalBytesReceived == 96000);
}
