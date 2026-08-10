#include "lumina/core/EventBinding.h"
#include "lumina/widgets/Rating.h"

#include <catch2/catch_test_macros.hpp>

using lumina::core::EventRouter;
using lumina::widgets::Rating;

namespace {
    struct ScopedEventRouter {
        EventRouter router;
        ~ScopedEventRouter() { lumina::core::clearCurrentEventRouter(); }
    };
} // namespace

TEST_CASE("Rating: build() carries the rating's own id and 5 stars by default", "[widgets][rating]") {
    Rating rating("r", 3);
    auto node = rating.build();
    CHECK(node.getId() == "r");
    const std::string& html = node.getOutput();
    CHECK(html.find("id=\"r\"") != std::string::npos);
    CHECK(html.find("class=\"lumina-rating\"") != std::string::npos);
    // 5 star buttons -- counting "<button" occurrences rather than the
    // "lumina-rating-star" class name, which (deliberately) appears
    // *twice* per filled star: once as the base class, once as the
    // prefix of "lumina-rating-star-filled".
    std::size_t count = 0;
    for (std::size_t pos = html.find("<button"); pos != std::string::npos;
         pos = html.find("<button", pos + 1)) {
        ++count;
    }
    CHECK(count == 5);
}

TEST_CASE("Rating: stars at or below value are filled, above it are not", "[widgets][rating]") {
    Rating rating("r", 3, 5);
    const std::string html = rating.build().getOutput();
    CHECK(html.find("value=\"1\" data-lumina-event=\"click\" data-lumina-target=\"r\">") != std::string::npos);

    // Star 3's button carries the filled class; star 4's doesn't.
    const auto star3 = html.find("value=\"3\"");
    const auto star4 = html.find("value=\"4\"");
    REQUIRE(star3 != std::string::npos);
    REQUIRE(star4 != std::string::npos);
    // Walk backward from each value="N" to its own <button ...> start to
    // check *that* button's class, not some other star's.
    const auto star3TagStart = html.rfind("<button", star3);
    const auto star4TagStart = html.rfind("<button", star4);
    const std::string star3Tag = html.substr(star3TagStart, star3 - star3TagStart);
    const std::string star4Tag = html.substr(star4TagStart, star4 - star4TagStart);
    CHECK(star3Tag.find("lumina-rating-star-filled") != std::string::npos);
    CHECK(star4Tag.find("lumina-rating-star-filled") == std::string::npos);
}

TEST_CASE("Rating: value 0 leaves every star unfilled", "[widgets][rating]") {
    Rating rating("r", 0, 5);
    CHECK(rating.build().getOutput().find("lumina-rating-star-filled") == std::string::npos);
}

TEST_CASE("Rating: renders stars in reverse DOM order for the CSS hover trick", "[widgets][rating]") {
    Rating rating("r", 0, 3);
    const std::string html = rating.build().getOutput();
    const auto pos3 = html.find("value=\"3\"");
    const auto pos2 = html.find("value=\"2\"");
    const auto pos1 = html.find("value=\"1\"");
    REQUIRE(pos3 != std::string::npos);
    REQUIRE(pos2 != std::string::npos);
    REQUIRE(pos1 != std::string::npos);
    // Star 3's button appears *first* in the raw HTML, then 2, then 1 --
    // see www/index.html's own .lumina-rating-star doc comment for why.
    CHECK(pos3 < pos2);
    CHECK(pos2 < pos1);
}

TEST_CASE("Rating: onClick() fires with the clicked star's 1-based value", "[widgets][rating][eventbinding]") {
    ScopedEventRouter scoped;
    lumina::core::setCurrentEventRouter(scoped.router);

    std::string clickedValue;
    Rating("r", 0).onClick([&](const std::string& v) { clickedValue = v; });

    scoped.router.dispatch("r", "click", "4");
    CHECK(clickedValue == "4");
}

TEST_CASE("Rating: custom attributes are appended and tracked", "[widgets][rating]") {
    Rating rating("r", 0);
    rating.attributes().set("aria-label", "Rate this");
    const std::string html = rating.build().getOutput();
    CHECK(html.find("aria-label=\"Rate this\"") != std::string::npos);
}
