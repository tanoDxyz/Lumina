#include "lumina/widgets/NotificationCenter.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>

using lumina::widgets::NotificationCenter;

TEST_CASE("NotificationCenter: push() adds a visible entry", "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    CHECK(toasts.size() == 0);
    toasts.push("connection restored", NotificationCenter::Level::Success);
    CHECK(toasts.size() == 1);

    const std::string html = toasts.build().getOutput();
    CHECK(html.find("connection restored") != std::string::npos);
}

TEST_CASE("NotificationCenter: sweep() removes an entry once its duration has elapsed",
          "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("gone soon", NotificationCenter::Level::Info, std::chrono::milliseconds(0));
    REQUIRE(toasts.size() == 1);

    toasts.sweep(std::chrono::steady_clock::now());
    CHECK(toasts.size() == 0);
}

TEST_CASE("NotificationCenter: sweep() leaves an entry that hasn't expired yet",
          "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("still here", NotificationCenter::Level::Info, std::chrono::minutes(5));

    toasts.sweep(std::chrono::steady_clock::now());
    CHECK(toasts.size() == 1);
}

TEST_CASE("NotificationCenter: sweep() only removes what's actually expired, not everything",
          "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("expires now", NotificationCenter::Level::Info, std::chrono::milliseconds(0));
    toasts.push("survives", NotificationCenter::Level::Info, std::chrono::minutes(5));
    REQUIRE(toasts.size() == 2);

    toasts.sweep(std::chrono::steady_clock::now());
    CHECK(toasts.size() == 1);
    CHECK(toasts.build().getOutput().find("survives") != std::string::npos);
}

TEST_CASE("NotificationCenter: Warn/Error entries get a bracketed prefix, Info/Success don't",
          "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("all good", NotificationCenter::Level::Info);
    toasts.push("nice", NotificationCenter::Level::Success);
    toasts.push("careful", NotificationCenter::Level::Warn);
    toasts.push("broken", NotificationCenter::Level::Error);

    const std::string html = toasts.build().getOutput();
    CHECK(html.find("[WARN]") != std::string::npos);
    CHECK(html.find("[ERROR]") != std::string::npos);
    // Info/Success text present without a bracket tag immediately before it.
    CHECK(html.find("[INFO]") == std::string::npos);
    CHECK(html.find("[SUCCESS]") == std::string::npos);
}

TEST_CASE("NotificationCenter: each toast is a real child VNode, not one blob", "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("first");
    toasts.push("second");

    auto node = toasts.build();
    REQUIRE(node.getChildren().size() == 2);
    CHECK(node.getChildren()[0].getId() == "toasts-toast-0");
    CHECK(node.getChildren()[1].getId() == "toasts-toast-1");
}

TEST_CASE("NotificationCenter: text is HTML-escaped", "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    toasts.push("<script>alert(1)</script>");
    const std::string html = toasts.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}

TEST_CASE("NotificationCenter: build() carries the panel's own id", "[widgets][notificationcenter]") {
    NotificationCenter toasts("toasts");
    CHECK(toasts.id() == "toasts");
    auto node = toasts.build();
    CHECK(node.getId() == "toasts");
    CHECK(node.getOutput().find("id=\"toasts\"") != std::string::npos);
}
