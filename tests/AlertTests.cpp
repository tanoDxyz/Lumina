#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Alert.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Alert;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Alert: build() carries its own id and message text", "[widgets][alert]") {
    Alert alert("form-alert", "3 errors found in this form");
    const std::string html = alert.build().getOutput();
    CHECK(html.find("id=\"form-alert\"") != std::string::npos);
    CHECK(html.find("3 errors found in this form") != std::string::npos);
}

TEST_CASE("Alert: Info and Success render no bracketed tag; Warn and Error do", "[widgets][alert]") {
    Alert info("a", "msg", Alert::Level::Info);
    CHECK(info.build().getOutput().find("[WARN]") == std::string::npos);
    CHECK(info.build().getOutput().find("[ERROR]") == std::string::npos);

    Alert success("a", "msg", Alert::Level::Success);
    CHECK(success.build().getOutput().find("[WARN]") == std::string::npos);
    CHECK(success.build().getOutput().find("[ERROR]") == std::string::npos);

    Alert warn("a", "msg", Alert::Level::Warn);
    CHECK(warn.build().getOutput().find("[WARN]") != std::string::npos);

    Alert error("a", "msg", Alert::Level::Error);
    CHECK(error.build().getOutput().find("[ERROR]") != std::string::npos);
}

TEST_CASE("Alert: each level renders a distinct accent color", "[widgets][alert]") {
    Alert info("a", "msg", Alert::Level::Info);
    Alert success("a", "msg", Alert::Level::Success);
    Alert warn("a", "msg", Alert::Level::Warn);
    Alert error("a", "msg", Alert::Level::Error);
    const std::string infoHtml = info.build().getOutput();
    const std::string successHtml = success.build().getOutput();
    const std::string warnHtml = warn.build().getOutput();
    const std::string errorHtml = error.build().getOutput();
    CHECK(infoHtml != successHtml);
    CHECK(successHtml != warnHtml);
    CHECK(warnHtml != errorHtml);
}

TEST_CASE("Alert: a non-dismissible alert renders no close button", "[widgets][alert]") {
    Alert alert("a", "msg", Alert::Level::Info, false);
    CHECK(alert.build().getOutput().find("data-lumina-event=\"click\"") == std::string::npos);
}

TEST_CASE("Alert: a dismissible alert renders a close button reporting to its own -dismiss target",
          "[widgets][alert]") {
    Alert alert("form-alert", "msg", Alert::Level::Info, true);
    const std::string html = alert.build().getOutput();
    CHECK(html.find("data-lumina-event=\"click\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"form-alert-dismiss\"") != std::string::npos);
}

TEST_CASE("Alert: setText()/setLevel() change the next build()'s output", "[widgets][alert]") {
    Alert alert("a", "first", Alert::Level::Info);
    CHECK(alert.build().getOutput().find("first") != std::string::npos);
    alert.setText("second");
    alert.setLevel(Alert::Level::Error);
    const std::string html = alert.build().getOutput();
    CHECK(html.find("second") != std::string::npos);
    CHECK(html.find("first") == std::string::npos);
    CHECK(html.find("[ERROR]") != std::string::npos);
}

TEST_CASE("Alert: onDismiss() fires when the close button reports back", "[widgets][alert][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    bool dismissed = false;
    Alert alert("form-alert", "msg", Alert::Level::Info, true);
    alert.onDismiss([&dismissed](const std::string&) { dismissed = true; });

    scoped.router.dispatch("form-alert-dismiss", "click", "");
    CHECK(dismissed);
}

TEST_CASE("Alert: message text is HTML-escaped", "[widgets][alert]") {
    Alert alert("a", "<script>alert(1)</script>");
    const std::string html = alert.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
}
