#include "lumina/layouts/Responsive.h"

#include <catch2/catch_test_macros.hpp>

using lumina::layouts::DeviceClass;
using lumina::layouts::Responsive;

TEST_CASE("Responsive: build() calls the builder matching the given device class",
          "[layouts][responsive]") {
    Responsive layout("region");
    layout.whenMobile([] { return lumina::core::VNode("m", "<div id=\"m\">mobile</div>"); });
    layout.whenTablet([] { return lumina::core::VNode("t", "<div id=\"t\">tablet</div>"); });
    layout.whenDesktop([] { return lumina::core::VNode("d", "<div id=\"d\">desktop</div>"); });

    CHECK(layout.build(DeviceClass::Mobile).getOutput().find("mobile") != std::string::npos);
    CHECK(layout.build(DeviceClass::Tablet).getOutput().find("tablet") != std::string::npos);
    CHECK(layout.build(DeviceClass::Desktop).getOutput().find("desktop") != std::string::npos);
}

TEST_CASE("Responsive: build() wraps the chosen builder's output in a container carrying this "
          "Responsive's own id",
          "[layouts][responsive]") {
    Responsive layout("region");
    layout.whenMobile([] { return lumina::core::VNode("inner", "<span id=\"inner\">hi</span>"); });

    auto node = layout.build(DeviceClass::Mobile);
    CHECK(node.getId() == "region");
    CHECK(node.getOutput().find("id=\"region\"") != std::string::npos);
    CHECK(node.getOutput().find("id=\"inner\"") != std::string::npos);
    CHECK(node.getChildren().size() == 1);
}

TEST_CASE("Responsive: an unregistered device class falls back to the nearest registered "
          "neighbor, not an empty container",
          "[layouts][responsive]") {
    // Only Desktop registered -- Mobile and Tablet should both still
    // resolve to *something*, per build()'s own documented fallback
    // order, rather than silently rendering nothing.
    Responsive desktopOnly("region");
    desktopOnly.whenDesktop([] { return lumina::core::VNode("d", "<div id=\"d\">desktop-only</div>"); });

    CHECK(desktopOnly.build(DeviceClass::Mobile).getOutput().find("desktop-only") != std::string::npos);
    CHECK(desktopOnly.build(DeviceClass::Tablet).getOutput().find("desktop-only") != std::string::npos);
    CHECK(desktopOnly.build(DeviceClass::Desktop).getOutput().find("desktop-only") != std::string::npos);
}

TEST_CASE("Responsive: Mobile prefers Tablet over Desktop when Mobile itself isn't registered",
          "[layouts][responsive]") {
    Responsive layout("region");
    layout.whenTablet([] { return lumina::core::VNode("t", "<div id=\"t\">tablet</div>"); });
    layout.whenDesktop([] { return lumina::core::VNode("d", "<div id=\"d\">desktop</div>"); });

    CHECK(layout.build(DeviceClass::Mobile).getOutput().find("tablet") != std::string::npos);
}

TEST_CASE("Responsive: Desktop prefers Tablet over Mobile when Desktop itself isn't registered",
          "[layouts][responsive]") {
    Responsive layout("region");
    layout.whenMobile([] { return lumina::core::VNode("m", "<div id=\"m\">mobile</div>"); });
    layout.whenTablet([] { return lumina::core::VNode("t", "<div id=\"t\">tablet</div>"); });

    CHECK(layout.build(DeviceClass::Desktop).getOutput().find("tablet") != std::string::npos);
}

TEST_CASE("Responsive: no builder registered at all renders an empty container, not a crash",
          "[layouts][responsive]") {
    Responsive layout("region");
    auto node = layout.build(DeviceClass::Desktop);
    CHECK(node.getId() == "region");
    CHECK(node.getChildren().empty());
}

TEST_CASE("Responsive: re-registering a builder for the same device class replaces the earlier "
          "one, same as EventRouter::on",
          "[layouts][responsive]") {
    Responsive layout("region");
    layout.whenMobile([] { return lumina::core::VNode("m", "<div id=\"m\">first</div>"); });
    layout.whenMobile([] { return lumina::core::VNode("m", "<div id=\"m\">second</div>"); });

    const std::string html = layout.build(DeviceClass::Mobile).getOutput();
    CHECK(html.find("second") != std::string::npos);
    CHECK(html.find("first") == std::string::npos);
}

// --- classifyDevice(width, height): the last-resort fallback ---------------
// Keyed off min(width, height), not width alone -- see DeviceClass.h's own
// doc comment for the real device (a 6.67" phone in landscape) that made
// width-alone the wrong signal. This overload is no longer the primary
// signal (see the classifyDevice(reportedClass, width, height) tests
// further down) -- these cases now cover what happens when a client never
// sends (or can't confidently compute) an actual classification.
TEST_CASE("classifyDevice: conventional Bootstrap/Tailwind-style breakpoints, applied to a "
          "square viewport (width == height, so either dimension would give the same answer)",
          "[layouts][responsive]") {
    CHECK(lumina::layouts::classifyDevice(0, 0) == DeviceClass::Mobile);
    CHECK(lumina::layouts::classifyDevice(767, 767) == DeviceClass::Mobile);
    CHECK(lumina::layouts::classifyDevice(768, 768) == DeviceClass::Tablet);
    CHECK(lumina::layouts::classifyDevice(1023, 1023) == DeviceClass::Tablet);
    CHECK(lumina::layouts::classifyDevice(1024, 1024) == DeviceClass::Desktop);
    CHECK(lumina::layouts::classifyDevice(4000, 4000) == DeviceClass::Desktop);
}

TEST_CASE("classifyDevice: a large phone in landscape stays classified as Mobile, not Tablet",
          "[layouts][responsive]") {
    // A 6.67" phone's actual CSS viewport class -- portrait is well
    // under the mobile ceiling, but its *width* in landscape alone
    // would land in the 768-1023 Tablet band. The shorter edge (still
    // ~410, the phone's own physical short side) is what has to win.
    CHECK(lumina::layouts::classifyDevice(410, 890) == DeviceClass::Mobile); // portrait
    CHECK(lumina::layouts::classifyDevice(890, 410) == DeviceClass::Mobile); // landscape -- the bug this fixes
}

TEST_CASE("classifyDevice: a real tablet stays classified as Tablet in both orientations",
          "[layouts][responsive]") {
    CHECK(lumina::layouts::classifyDevice(810, 1080) == DeviceClass::Tablet); // portrait
    CHECK(lumina::layouts::classifyDevice(1080, 810) == DeviceClass::Tablet); // landscape
}

TEST_CASE("classifyDevice: an ultra-wide desktop window with a short height still classifies "
          "as Mobile/Tablet by its shorter edge, not Desktop by its width",
          "[layouts][responsive]") {
    // Not a real-world device shape, but a direct consequence of "key off
    // the shorter edge" worth asserting explicitly -- min(width, height)
    // means a very short window is never miscategorized as Desktop just
    // because it happens to be wide.
    CHECK(lumina::layouts::classifyDevice(3000, 600) == DeviceClass::Mobile);
}

// --- classifyDevice(reportedClass, width, height): the primary signal ------
// The client's own report (see www/index.html's own
// classifyDeviceClientSide() -- User-Agent plus touch-capability feature
// detection, the same mechanism Quasar's Platform.is uses) wins whenever
// it's a recognized value, regardless of what width/height would have
// implied on their own.
TEST_CASE("classifyDevice: a recognized reported class wins outright, even when the "
          "width/height alone would have implied something else",
          "[layouts][responsive]") {
    // A phone-shaped viewport that's nonetheless reported as "tablet" --
    // implausible in practice, but proves the reported string genuinely
    // takes priority over the size fallback rather than just agreeing
    // with it by coincidence.
    CHECK(lumina::layouts::classifyDevice("tablet", 300, 300) == DeviceClass::Tablet);
    CHECK(lumina::layouts::classifyDevice("mobile", 3000, 3000) == DeviceClass::Mobile);
    CHECK(lumina::layouts::classifyDevice("desktop", 300, 300) == DeviceClass::Desktop);
}

TEST_CASE("classifyDevice: an unrecognized or empty reported class falls back to width/height",
          "[layouts][responsive]") {
    // Covers a connection whose client never sent a report yet (empty
    // string, e.g. before the first "viewport" message lands) and a
    // malformed/future value this build doesn't recognize -- both fall
    // through to the same last-resort fallback as the two-argument
    // overload, not silently misclassified as Mobile by default.
    CHECK(lumina::layouts::classifyDevice("", 300, 300) == DeviceClass::Mobile);
    CHECK(lumina::layouts::classifyDevice("", 900, 1200) == DeviceClass::Tablet);
    CHECK(lumina::layouts::classifyDevice("phone", 3000, 3000) == DeviceClass::Desktop); // unrecognized string
}

TEST_CASE("classifyDevice: the landscape-phone bug stays fixed even via the fallback path",
          "[layouts][responsive]") {
    // Same real-device case as the two-argument overload's own test
    // above, exercised through the three-argument overload's fallback
    // branch specifically, so a future change to how the fallback is
    // invoked can't quietly reintroduce it.
    CHECK(lumina::layouts::classifyDevice("", 890, 410) == DeviceClass::Mobile);
}
