// Responsive: a small dashboard whose *layout structure*, not just its
// styling, differs by device class, built on lumina::layouts::Responsive
// (the branch happens in C++, not CSS media queries). Mobile gets one
// stacked Column (nav row above the content); Tablet gets a two-pane Row
// (nav column beside content+stats); Desktop gets a three-pane Row (nav,
// content, stats each their own column). One shared State<std::string>
// (which nav section is selected) drives all three, so this is one app
// rendered three structurally different ways, not three unrelated pages.
//
// Deliberately not built on Server::renderOn()/renderAll(): those
// broadcast the same tree to every connection, which is wrong here, since
// a phone and a desktop watching the same page must each see their own
// layout. Instead this writes a small per-connection render loop by
// hand: classify each connection's own last-reported device into a
// DeviceClass, build that connection's own tree, diff it against its own
// previous tree (`previousTrees`), and send just that connection its own
// patches via sendPatchesTo() -- never broadcastPatches().
//
// Like every widget example: runResponsiveDsl()/runResponsiveExplicit()
// build and serve the same app two ways, picked by main() via
// `--style=dsl|explicit` (default: dsl) through support/ExampleCli.h.
//
// Resize the browser window (or open on an actual phone) to see the
// layout restructure, not just reflow. Rotating a phone to landscape
// keeps it classified as Mobile, not Tablet -- classification comes from
// the client-reported User-Agent/touch-capability signal, not raw
// viewport size (see DeviceClass.h).
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/DeviceClass.h"
#include "lumina/layouts/Responsive.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Label.h"

#include "support/ExampleCli.h"

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <unordered_map>
#include <utility>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::DeviceClass;
using lumina::layouts::Responsive;
using lumina::layouts::Row;
using lumina::widgets::Button;
using lumina::widgets::Label;

namespace {
    // Three nav sections, shared across all three layouts -- the only
    // thing that differs between them is how (and where) these get
    // arranged, never what they are.
    constexpr const char* kSections[] = {"Home", "Reports", "Settings"};

    // One nav button per section, all reporting through the same
    // State<std::string> regardless of which layout renders them -- see
    // this file's own top comment.
    lumina::core::VNode buildNavButton(const std::string& section, const std::string& current,
                                        lumina::core::State<std::string>& currentSection) {
        Button button("nav-" + section, current == section ? "* " + section : section);
        if (current == section) {
            button.style().background = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
        }
        button.onClick([&currentSection, section](const std::string&) { currentSection.set(section); });
        return button.build();
    }

    lumina::core::VNode buildContent(const std::string& current) {
        Column content("content-body");
        content.style().gap = 8;
        Label heading("content-heading", "Viewing: " + current);
        heading.style().fontSize = 20;
        content.addChild(heading.build());
        content.addChild(
            Label("content-body-text", "This is the " + current + " section's own content area.").build());
        return content.build();
    }

    lumina::core::VNode buildStats() {
        Column stats("stats-panel");
        stats.style().gap = 4;
        stats.addChild(Label("stat-users", "Users: 128").build());
        stats.addChild(Label("stat-revenue", "Revenue: $4.2k").build());
        stats.addChild(Label("stat-uptime", "Uptime: 99.98%").build());
        return stats.build();
    }

    // Mobile: one column, everything stacked vertically -- nav is a
    // horizontal Row of buttons *above* the content (not its own
    // sidebar column), and stats sit below the content, last. No Row
    // wraps the whole layout at all; the phone-width case is genuinely
    // one flow, not a squeezed-down version of the wider layouts.
    lumina::core::VNode buildMobileDashboard(const std::string& current, lumina::core::State<std::string>& section) {
        // Reached from buildPage()'s still-open "app-root" builder scope --
        // this guard stops every named local here from auto-registering a
        // second, spurious copy into "app-root" (see
        // lumina/core/Builder.h's SuppressAutoRegister).
        lumina::core::SuppressAutoRegister noAuto;
        Column root("dashboard-mobile");
        root.style().gap = 12;

        Row nav("nav-row");
        nav.style().gap = 8;
        for (const char* s : kSections) {
            nav.addChild(buildNavButton(s, current, section));
        }
        root.addChild(nav.build());
        root.addChild(buildContent(current));
        root.addChild(buildStats());
        return root.build();
    }

    // Tablet: two panes side by side -- a narrow nav column (buttons
    // stacked vertically, not in a row) beside a wider column holding
    // content with stats folded in underneath it. Still only two panes,
    // not three: there's room for a sidebar but not for stats to earn
    // their own dedicated column yet.
    lumina::core::VNode buildTabletDashboard(const std::string& current, lumina::core::State<std::string>& section) {
        // See buildMobileDashboard()'s own comment -- same reasoning.
        lumina::core::SuppressAutoRegister noAuto;
        Row root("dashboard-tablet");
        root.style().gap = 16;

        Column nav("nav-column");
        nav.style().gap = 8;
        nav.style().width = lumina::style::Length::px(140);
        for (const char* s : kSections) {
            nav.addChild(buildNavButton(s, current, section));
        }
        root.addChild(nav.build());

        Column mainAndStats("main-and-stats");
        mainAndStats.style().gap = 16;
        mainAndStats.addChild(buildContent(current));
        mainAndStats.addChild(buildStats());
        root.addChild(mainAndStats.build());

        return root.build();
    }

    // Desktop: three panes side by side -- nav, content, and stats each
    // get their own column, none of them stacked inside another.
    lumina::core::VNode buildDesktopDashboard(const std::string& current,
                                               lumina::core::State<std::string>& section) {
        // See buildMobileDashboard()'s own comment -- same reasoning.
        lumina::core::SuppressAutoRegister noAuto;
        Row root("dashboard-desktop");
        root.style().gap = 24;

        Column nav("nav-column");
        nav.style().gap = 8;
        nav.style().width = lumina::style::Length::px(160);
        for (const char* s : kSections) {
            nav.addChild(buildNavButton(s, current, section));
        }
        root.addChild(nav.build());

        Column contentColumn("content-column");
        contentColumn.style().flexGrow = 1;
        contentColumn.addChild(buildContent(current));
        root.addChild(contentColumn.build());

        Column statsColumn("stats-column");
        statsColumn.style().width = lumina::style::Length::px(200);
        statsColumn.addChild(buildStats());
        root.addChild(statsColumn.build());

        return root.build();
    }

    lumina::core::VNode buildPage(DeviceClass device, int viewportWidth, int viewportHeight,
                                   const std::string& current, lumina::core::State<std::string>& section) {
        return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
            const char* deviceName =
                device == DeviceClass::Mobile ? "Mobile" : device == DeviceClass::Tablet ? "Tablet" : "Desktop";
            Label("device-label",
                  std::format("Device: {} (viewport: {}x{}px)", deviceName, viewportWidth, viewportHeight));

            Responsive dashboard("dashboard");
            dashboard.whenMobile([&] { return buildMobileDashboard(current, section); });
            dashboard.whenTablet([&] { return buildTabletDashboard(current, section); });
            dashboard.whenDesktop([&] { return buildDesktopDashboard(current, section); });
            lumina::core::registerWithCurrentParent(dashboard.build(device));
        }).build();
    }

    // Rebuilds and re-diffs every open connection's own tree individually
    // -- see this file's top comment for why this can't be
    // Server::renderAll(). `previousTrees` is this app's own
    // per-connection diff baseline map, pruned the same way Server's own
    // renderAll() prunes `previousTreeByConnection`.
    template <bool SSL>
    void renderAllConnections(lumina::net::Server<SSL>& server, lumina::core::State<std::string>& section,
                               std::unordered_map<std::uint64_t, lumina::core::VNode>& previousTrees) {
        const auto activeConnections = server.connections();
        for (const auto& connection : activeConnections) {
            const auto device = lumina::layouts::classifyDevice(
                connection.reportedDeviceClass, connection.viewportWidth, connection.viewportHeight);
            const lumina::core::VNode newTree =
                buildPage(device, connection.viewportWidth, connection.viewportHeight, section.get(), section);
            auto& previous = previousTrees[connection.id];
            const auto patches = lumina::core::diffTrees(previous, newTree);
            server.sendPatchesTo(connection.id, patches);
            previous = newTree;
        }
        std::erase_if(previousTrees, [&activeConnections](const auto& entry) {
            return std::ranges::none_of(
                activeConnections, [&entry](const auto& c) { return c.id == entry.first; });
        });
    }

    int runResponsiveDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> section("Home");

        // Initial HTML for a connection whose device isn't known yet --
        // classifyDevice("", 0, 0) falls through to Mobile, the same
        // default a real connection gets before its own reportViewport()
        // lands.
        const lumina::core::VNode initial = buildPage(DeviceClass::Mobile, 0, 0, section.get(), section);
        lumina::net::Server<false> server(std::move(config), initial.getOutput());

        std::unordered_map<std::uint64_t, lumina::core::VNode> previousTrees;
        auto renderAll = [&] { renderAllConnections(server, section, previousTrees); };

        server.onConnectionsChanged(renderAll);
        server.onViewportChanged(renderAll);
        section.subscribe([&](const std::string&) { renderAll(); });

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // The per-connection render loop itself is identical either way --
    // "DSL vs. explicit" is about how buildPage()'s own tree gets
    // assembled, not about the render loop wired around it.
    int runResponsiveExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::string> section("Home");

        const lumina::core::VNode initial = buildPage(DeviceClass::Mobile, 0, 0, section.get(), section);
        lumina::net::Server<false> server(std::move(config), initial.getOutput());

        std::unordered_map<std::uint64_t, lumina::core::VNode> previousTrees;
        auto renderAll = [&] { renderAllConnections(server, section, previousTrees); };

        server.onConnectionsChanged(renderAll);
        server.onViewportChanged(renderAll);
        section.subscribe([&](const std::string&) { renderAll(); });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runResponsiveDsl, runResponsiveExplicit);
}
