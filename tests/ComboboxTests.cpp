#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Combobox.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Combobox;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Combobox: build() carries its own id and the field's change marker", "[widgets][combobox]") {
    Combobox box("plan", {"Basic", "Pro"}, "Basic", false, "Choose a plan...");
    const std::string html = box.build().getOutput();
    CHECK(html.find("id=\"plan\"") != std::string::npos);
    CHECK(html.find("data-lumina-event=\"change\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"plan\"") != std::string::npos);
    CHECK(html.find("value=\"Basic\"") != std::string::npos);
    CHECK(html.find("placeholder=\"Choose a plan...\"") != std::string::npos);
}

TEST_CASE("Combobox: closed renders no dropdown panel at all", "[widgets][combobox]") {
    Combobox box("plan", {"Basic", "Pro"});
    auto node = box.build();
    CHECK(node.getOutput().find("lumina-menu-panel") == std::string::npos);
    CHECK(node.getChildren().size() == 2); // field + trigger, no list
}

TEST_CASE("Combobox: open renders one option button per entry, all sharing the -menu target",
          "[widgets][combobox]") {
    Combobox box("plan", {"Basic", "Pro", "Enterprise"}, "", true);
    auto node = box.build();
    const std::string& html = node.getOutput();
    CHECK(html.find("lumina-menu-panel") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"plan-menu\" value=\"Basic\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"plan-menu\" value=\"Pro\"") != std::string::npos);
    CHECK(html.find("data-lumina-target=\"plan-menu\" value=\"Enterprise\"") != std::string::npos);
    CHECK(node.getChildren().size() == 3); // field + trigger + list
}

TEST_CASE("Combobox: the trigger reports the shared -menu target with no value",
          "[widgets][combobox]") {
    Combobox box("plan", {"Basic"});
    const std::string html = box.build().getOutput();
    CHECK(html.find("data-lumina-target=\"plan-menu\"") != std::string::npos);
}

TEST_CASE("Combobox: closing again removes the dropdown", "[widgets][combobox]") {
    Combobox box("plan", {"Basic"}, "", true);
    CHECK(box.build().getOutput().find("lumina-menu-panel") != std::string::npos);
    box.setOpen(false);
    CHECK(box.build().getOutput().find("lumina-menu-panel") == std::string::npos);
}

TEST_CASE("Combobox: setValue() changes the field's own rendered value regardless of `options`",
          "[widgets][combobox]") {
    Combobox box("plan", {"Basic", "Pro"}, "Basic");
    box.setValue("Something else entirely");
    CHECK(box.build().getOutput().find("value=\"Something else entirely\"") != std::string::npos);
}

TEST_CASE("Combobox: onChange() and onMenuClick() are independent -- picking an option doesn't "
          "fire onChange(), typing doesn't fire onMenuClick()",
          "[widgets][combobox][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string changed, menuValue;
    bool menuFired = false;
    Combobox box("plan", {"Basic", "Pro"});
    box.onChange([&changed](const std::string& v) { changed = v; });
    box.onMenuClick([&menuValue, &menuFired](const std::string& v) {
        menuValue = v;
        menuFired = true;
    });

    scoped.router.dispatch("plan", "change", "Custom Plan");
    CHECK(changed == "Custom Plan");
    CHECK_FALSE(menuFired);

    scoped.router.dispatch("plan-menu", "click", "");
    CHECK(menuFired);
    CHECK(menuValue.empty());
    CHECK(changed == "Custom Plan"); // unchanged by the trigger click

    scoped.router.dispatch("plan-menu", "click", "Pro");
    CHECK(menuValue == "Pro");
}

TEST_CASE("Combobox: option text and field value are HTML-escaped", "[widgets][combobox]") {
    Combobox box("plan", {"<script>alert(1)</script>"}, "<b>", true);
    const std::string html = box.build().getOutput();
    CHECK(html.find("<script>alert") == std::string::npos);
    CHECK(html.find("&lt;script&gt;") != std::string::npos);
    CHECK(html.find("value=\"<b>\"") == std::string::npos);
    CHECK(html.find("value=\"&lt;b&gt;\"") != std::string::npos);
}
