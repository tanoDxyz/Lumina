#include "lumina/widgets/Gauge.h"

#include <catch2/catch_test_macros.hpp>

using lumina::widgets::Gauge;

TEST_CASE("Gauge: build() carries the gauge's own id and an <svg>", "[widgets][gauge]") {
    Gauge gauge("cpu-gauge", 42.0);
    auto node = gauge.build();
    CHECK(node.getId() == "cpu-gauge");
    const std::string& html = node.getOutput();
    CHECK(html.find("<svg id=\"cpu-gauge\"") != std::string::npos);
    CHECK(html.find("</svg>") != std::string::npos);
}

TEST_CASE("Gauge: the value (and unit) appear in the readout text", "[widgets][gauge]") {
    Gauge gauge("g", 42.0, 0.0, 100.0);
    gauge.setUnit("%");
    const std::string html = gauge.build().getOutput();
    CHECK(html.find(">42%</text>") != std::string::npos);
}

TEST_CASE("Gauge: no zones set renders one neutral track path", "[widgets][gauge]") {
    Gauge gauge("g", 50.0);
    const std::string html = gauge.build().getOutput();
    // One neutral (currentColor, low-opacity) arc path for the whole track.
    CHECK(html.find("stroke=\"currentColor\" stroke-width=\"14\" stroke-opacity=\"0.15\"") != std::string::npos);
}

TEST_CASE("Gauge: zones render as their own colored path segments", "[widgets][gauge]") {
    Gauge gauge("g", 50.0, 0.0, 100.0);
    gauge.setZones({
        {.upTo = 60.0, .color = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c)},
        {.upTo = 100.0, .color = lumina::style::Color::rgb(0xe0, 0x5a, 0x5a)},
    });
    const std::string html = gauge.build().getOutput();
    CHECK(html.find("rgba(92,184,92,1)") != std::string::npos);
    CHECK(html.find("rgba(224,90,90,1)") != std::string::npos);
    // Fully covered by zones -- no leftover neutral segment.
    CHECK(html.find("stroke-opacity=\"0.15\"") == std::string::npos);
}

TEST_CASE("Gauge: zones that don't cover the full range leave a neutral remainder",
          "[widgets][gauge]") {
    Gauge gauge("g", 50.0, 0.0, 100.0);
    gauge.setZones({{.upTo = 60.0, .color = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c)}});
    const std::string html = gauge.build().getOutput();
    CHECK(html.find("rgba(92,184,92,1)") != std::string::npos);
    CHECK(html.find("stroke-opacity=\"0.15\"") != std::string::npos);
}

TEST_CASE("Gauge: an out-of-range value is clamped, not left to point off the dial",
          "[widgets][gauge]") {
    Gauge under("g1", -50.0, 0.0, 100.0);
    Gauge over("g2", 500.0, 0.0, 100.0);
    // Doesn't crash or produce nonsensical output either way -- the
    // readout still shows the caller's raw (unclamped) value, only the
    // needle's *position* is clamped (see build()'s own fraction clamp).
    CHECK(under.build().getOutput().find(">-50<") != std::string::npos);
    CHECK(over.build().getOutput().find(">500<") != std::string::npos);
}

TEST_CASE("Gauge: setValue() updates what build() renders", "[widgets][gauge]") {
    Gauge gauge("g", 10.0);
    gauge.setValue(77.0);
    CHECK(gauge.getValue() == 77.0);
    CHECK(gauge.build().getOutput().find(">77</text>") != std::string::npos);
}
