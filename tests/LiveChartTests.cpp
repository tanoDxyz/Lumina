#include "lumina/widgets/LiveChart.h"

#include <catch2/catch_test_macros.hpp>

using lumina::widgets::LiveChart;

TEST_CASE("LiveChart: push() grows up to capacity, then evicts the oldest point", "[widgets][livechart]") {
    LiveChart chart("cpu", LiveChart::Kind::Line, /*capacity=*/3, 400, 200);
    chart.addSeries({.name = "cpu"});

    chart.push("t0", 10.0);
    chart.push("t1", 20.0);
    chart.push("t2", 30.0);
    CHECK(chart.size() == 3);
    CHECK(chart.capacity() == 3);

    // A fourth push should evict "t0" -- the window stays at capacity,
    // not growing to 4.
    chart.push("t3", 40.0);
    CHECK(chart.size() == 3);

    const std::string html = chart.build().getOutput();
    CHECK(html.find(">t0<") == std::string::npos);
    CHECK(html.find(">t1<") != std::string::npos);
    CHECK(html.find(">t2<") != std::string::npos);
    CHECK(html.find(">t3<") != std::string::npos);
}

TEST_CASE("LiveChart: capacity 0 is clamped to at least 1", "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, /*capacity=*/0, 200, 100);
    CHECK(chart.capacity() == 1);
    chart.addSeries({.name = "s"});
    chart.push("a", 1.0);
    chart.push("b", 2.0);
    CHECK(chart.size() == 1);
}

TEST_CASE("LiveChart: build() produces an <svg> carrying the chart's own id", "[widgets][livechart]") {
    LiveChart chart("metrics-chart", LiveChart::Kind::Line, 10, 480, 240);
    chart.addSeries({.name = "cpu"});
    chart.push("t0", 42.0);

    auto node = chart.build();
    CHECK(node.getId() == "metrics-chart");
    const std::string& html = node.getOutput();
    CHECK(html.find("<svg id=\"metrics-chart\"") != std::string::npos);
    CHECK(html.find("</svg>") != std::string::npos);
}

TEST_CASE("LiveChart: pulseLatest draws an animated ring on the newest Line point by default",
          "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "s"});
    chart.push("t0", 5.0);
    chart.push("t1", 9.0);

    CHECK(chart.build().getOutput().find("<animate") != std::string::npos);
}

TEST_CASE("LiveChart: setPulseLatest(false) removes the pulse animation", "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "s"});
    chart.push("t0", 5.0);
    chart.setPulseLatest(false);

    CHECK(chart.build().getOutput().find("<animate") == std::string::npos);
}

TEST_CASE("LiveChart: pulse is skipped for Kind::Bar (no well-defined single newest point)",
          "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Bar, 10, 400, 200);
    chart.addSeries({.name = "s"});
    chart.push("t0", 5.0);
    chart.push("t1", 9.0);

    CHECK(chart.build().getOutput().find("<animate") == std::string::npos);
}

TEST_CASE("LiveChart: latest-value readout shows an up trend arrow when the value rises",
          "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "cpu"});
    chart.push("t0", 10.0);
    chart.push("t1", 25.0);

    const std::string html = chart.build().getOutput();
    CHECK(html.find("cpu: 25") != std::string::npos);
    CHECK(html.find("\xe2\x96\xb2") != std::string::npos); // U+25B2 BLACK UP-POINTING TRIANGLE
}

TEST_CASE("LiveChart: latest-value readout shows a down trend arrow when the value falls",
          "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "cpu"});
    chart.push("t0", 25.0);
    chart.push("t1", 10.0);

    const std::string html = chart.build().getOutput();
    CHECK(html.find("\xe2\x96\xbc") != std::string::npos); // U+25BC BLACK DOWN-POINTING TRIANGLE
}

TEST_CASE("LiveChart: setShowLatestValues(false) omits the readout strip", "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "cpu"});
    chart.push("t0", 10.0);
    chart.push("t1", 25.0);
    chart.setShowLatestValues(false);

    CHECK(chart.build().getOutput().find("cpu: 25") == std::string::npos);
}

TEST_CASE("LiveChart: push() with fewer values than registered series pads the rest with 0",
          "[widgets][livechart]") {
    LiveChart chart("c", LiveChart::Kind::Line, 10, 400, 200);
    chart.addSeries({.name = "cpu"});
    chart.addSeries({.name = "mem"});
    chart.push("t0", std::vector<double>{50.0}); // only cpu supplied

    const std::string html = chart.build().getOutput();
    CHECK(html.find("cpu: 50") != std::string::npos);
    CHECK(html.find("mem: 0") != std::string::npos);
}
