// ServerStats: exposes Server's own introspection utilities --
// Server::stats() (uptime, connection churn, traffic totals) and
// Server::connections() (per-connection id, connected-for, device class,
// viewport, remote address, User-Agent, traffic) -- as a live dashboard.
// Not a widget example: core framework introspection.
//
// Driven by Server::runEvery(), not a click or State<T> mutation -- stats
// change on their own (time passes, traffic accumulates) even with zero
// user interaction. onConnectionsChanged() is also wired separately, so a
// client that connects between ticks sees a current page immediately
// rather than the static HTML baked in at construction.
//
// buildUi() takes its data (ServerStats, an outbound-rate figure, the
// connection list) as plain parameters rather than reading `server`
// itself, since `server`'s own constructor needs this function's output
// before `server` exists to be captured -- a mostly-default ServerStats{}
// with `startedAt` seeded to "now" is the "nothing has happened yet"
// first render.
//
// Like every widget example: runServerStatsDsl()/runServerStatsExplicit()
// build and serve the same app two ways, picked by main() via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Open this page in more than one tab to see the connection count and
// table grow live; close a tab to see it shrink. The "msg/s" figure is
// computed by this file, diffing two ServerStats snapshots a runEvery()
// tick apart.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/Builder.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/DeviceClass.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Table.h"

#include "support/ExampleCli.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string>
#include <utility>
#include <vector>

using lumina::layouts::Card;
using lumina::layouts::CardProps;
using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::DeviceClass;
using lumina::widgets::Label;
using lumina::widgets::Table;

namespace {
    std::string formatDuration(std::chrono::system_clock::duration d) {
        const auto totalSeconds = std::chrono::duration_cast<std::chrono::seconds>(d).count();
        const auto hours = totalSeconds / 3600;
        const auto minutes = (totalSeconds % 3600) / 60;
        const auto seconds = totalSeconds % 60;
        if (hours > 0) return std::format("{}h {}m {}s", hours, minutes, seconds);
        if (minutes > 0) return std::format("{}m {}s", minutes, seconds);
        return std::format("{}s", seconds);
    }

    std::string formatBytes(std::uint64_t bytes) {
        if (bytes < 1024) return std::format("{} B", bytes);
        if (bytes < 1024 * 1024) return std::format("{:.1f} KB", static_cast<double>(bytes) / 1024.0);
        return std::format("{:.1f} MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    }

    std::string deviceName(DeviceClass device) {
        switch (device) {
            case DeviceClass::Mobile: return "Mobile";
            case DeviceClass::Tablet: return "Tablet";
            case DeviceClass::Desktop: default: return "Desktop";
        }
    }

    // Long User-Agent strings would otherwise blow out the table's own
    // column width -- this is purely a display truncation, the full
    // string is still what ConnectionInfo::userAgent itself carries.
    std::string truncate(const std::string& text, std::size_t maxLen) {
        return text.size() <= maxLen ? text : text.substr(0, maxLen - 1) + "...";
    }

    // SuppressAutoRegister makes this safe to call from anywhere,
    // including from inside another still-open DSL scope (see buildUi()
    // below) -- without it, `statsCard`'s own destructor would
    // auto-register a second, spurious copy into whatever scope is active
    // higher up the call stack (see lumina/core/Builder.h).
    lumina::core::VNode buildStatsCard(const lumina::net::ServerStats& stats, double outboundMessagesPerSecond) {
        lumina::core::SuppressAutoRegister noAuto;
        Card statsCard(CardProps{.id = "stats-card"}, [&] {
            Label("uptime-label", "Uptime: " + formatDuration(stats.uptime()));
            Label(
                "connections-label",
                std::format(
                    "Connections: {} currently open · {} accepted · {} closed (lifetime)",
                    stats.currentConnections, stats.totalConnectionsAccepted, stats.totalConnectionsClosed));
            Label(
                "sent-label",
                std::format(
                    "Sent: {} messages · {}", stats.totalMessagesSent, formatBytes(stats.totalBytesSent)));
            Label(
                "received-label",
                std::format(
                    "Received: {} messages · {}", stats.totalMessagesReceived,
                    formatBytes(stats.totalBytesReceived)));
            Label(
                "rate-label", std::format("Outbound throughput: {:.1f} msg/s (last interval)",
                                           outboundMessagesPerSecond));
        });
        return statsCard.build();
    }

    // Same SuppressAutoRegister reasoning as buildStatsCard() above.
    lumina::core::VNode buildConnectionsCard(const std::vector<lumina::net::ConnectionInfo>& connections) {
        lumina::core::SuppressAutoRegister noAuto;
        Card connectionsCard(CardProps{.id = "connections-card"}, [&] {
            Label("connections-title", std::format("{} connection(s)", connections.size()));

            Table table(
                "connections-table",
                {"ID", "Device", "Viewport", "Connected For", "Remote Address", "User-Agent", "Sent", "Received"});
            for (const auto& connection : connections) {
                const auto device = lumina::layouts::classifyDevice(
                    connection.reportedDeviceClass, connection.viewportWidth, connection.viewportHeight);
                table.addRow(
                    std::to_string(connection.id),
                    {
                        std::to_string(connection.id),
                        deviceName(device),
                        std::format("{}x{}", connection.viewportWidth, connection.viewportHeight),
                        formatDuration(std::chrono::system_clock::now() - connection.connectedSince),
                        connection.remoteAddress,
                        truncate(connection.userAgent, 40),
                        std::format("{} · {}", connection.messagesSent, formatBytes(connection.bytesSent)),
                        std::format("{} · {}", connection.messagesReceived, formatBytes(connection.bytesReceived)),
                    });
            }
        });
        return connectionsCard.build();
    }

    int runServerStatsDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        auto buildUi = [](const lumina::net::ServerStats& stats, double outboundRate,
                           const std::vector<lumina::net::ConnectionInfo>& connections) {
            // Safe to call buildStatsCard()/buildConnectionsCard() from
            // inside this already-open Column scope -- each opens its own
            // SuppressAutoRegister guard internally.
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("title-label", "Lumina Server Stats");
                lumina::core::registerWithCurrentParent(buildStatsCard(stats, outboundRate));
                lumina::core::registerWithCurrentParent(buildConnectionsCard(connections));
            }).build();
        };

        lumina::net::Server<false> server(
            std::move(config), buildUi(lumina::net::ServerStats{.startedAt = std::chrono::system_clock::now()}, 0.0, {}).getOutput());

        // Tracked across ticks (a plain local, not State<T> -- just this
        // file's own bookkeeping) so "msg/s" reflects change since the
        // previous render, not since the server started.
        lumina::net::ServerStats previousStats{};
        auto previousTickTime = std::chrono::steady_clock::now();

        auto renderNow = [&] {
            const auto stats = server.stats();
            const auto now = std::chrono::steady_clock::now();
            const double elapsedSeconds = std::chrono::duration<double>(now - previousTickTime).count();
            const double outboundRate =
                elapsedSeconds > 0.001
                    ? static_cast<double>(stats.totalMessagesSent - previousStats.totalMessagesSent) /
                          elapsedSeconds
                    : 0.0;
            previousStats = stats;
            previousTickTime = now;
            return buildUi(stats, outboundRate, server.connections());
        };

        server.onConnectionsChanged([&server, &renderNow] { server.renderAll(renderNow); });
        server.runEvery(std::chrono::seconds(1), [&server, &renderNow] { server.renderAll(renderNow); });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runServerStatsDsl() line for line.
    int runServerStatsExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        auto buildUi = [](const lumina::net::ServerStats& stats, double outboundRate,
                           const std::vector<lumina::net::ConnectionInfo>& connections) {
            Label titleLabel("title-label", "Lumina Server Stats");

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(titleLabel.build());
            root.addChild(buildStatsCard(stats, outboundRate));
            root.addChild(buildConnectionsCard(connections));
            return root.build();
        };

        lumina::net::Server<false> server(
            std::move(config), buildUi(lumina::net::ServerStats{.startedAt = std::chrono::system_clock::now()}, 0.0, {}).getOutput());

        lumina::net::ServerStats previousStats{};
        auto previousTickTime = std::chrono::steady_clock::now();

        auto renderNow = [&] {
            const auto stats = server.stats();
            const auto now = std::chrono::steady_clock::now();
            const double elapsedSeconds = std::chrono::duration<double>(now - previousTickTime).count();
            const double outboundRate =
                elapsedSeconds > 0.001
                    ? static_cast<double>(stats.totalMessagesSent - previousStats.totalMessagesSent) /
                          elapsedSeconds
                    : 0.0;
            previousStats = stats;
            previousTickTime = now;
            return buildUi(stats, outboundRate, server.connections());
        };

        server.onConnectionsChanged([&server, &renderNow] { server.renderAll(renderNow); });
        server.runEvery(std::chrono::seconds(1), [&server, &renderNow] { server.renderAll(renderNow); });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runServerStatsDsl, runServerStatsExplicit);
}
