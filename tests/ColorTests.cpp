#include "lumina/style/Color.h"

#include <catch2/catch_test_macros.hpp>

using lumina::style::Color;

TEST_CASE("Color: rgb() sets alpha to 1", "[color]") {
    auto c = Color::rgb(10, 20, 30);
    CHECK(c.r == 10);
    CHECK(c.g == 20);
    CHECK(c.b == 30);
    CHECK(c.a == 1.0f);
}

TEST_CASE("Color: rgba() sets an explicit alpha", "[color]") {
    auto c = Color::rgba(10, 20, 30, 0.25f);
    CHECK(c.a == 0.25f);
}

TEST_CASE("Color: toCss() format", "[color]") {
    CHECK(Color::rgb(238, 174, 92).toCss() == "rgba(238,174,92,1)");
    CHECK(Color::rgba(0, 0, 0, 0.5f).toCss() == "rgba(0,0,0,0.5)");
}

TEST_CASE("Color: hex() parses 6-digit form, with and without '#'", "[color]") {
    auto withHash = Color::hex("#EEAE5C");
    auto withoutHash = Color::hex("EEAE5C");
    CHECK(withHash == withoutHash);
    CHECK(withHash.r == 0xEE);
    CHECK(withHash.g == 0xAE);
    CHECK(withHash.b == 0x5C);
    CHECK(withHash.a == 1.0f);
}

TEST_CASE("Color: hex() parses 6-digit lowercase", "[color]") {
    auto c = Color::hex("#eeae5c");
    CHECK(c.r == 0xEE);
    CHECK(c.g == 0xAE);
    CHECK(c.b == 0x5C);
}

TEST_CASE("Color: hex() parses 3-digit shorthand by doubling each digit", "[color]") {
    auto c = Color::hex("#f0a");
    CHECK(c.r == 0xFF);
    CHECK(c.g == 0x00);
    CHECK(c.b == 0xAA);
}

TEST_CASE("Color: hex() falls back to black on malformed input", "[color]") {
    auto tooShort = Color::hex("#zz");
    CHECK(tooShort.r == 0);
    CHECK(tooShort.g == 0);
    CHECK(tooShort.b == 0);

    auto wrongLength = Color::hex("#12345");
    CHECK(wrongLength.r == 0);
    CHECK(wrongLength.g == 0);
    CHECK(wrongLength.b == 0);
}

TEST_CASE("Color: withAlpha() preserves RGB, replaces alpha", "[color]") {
    auto c = Color::rgb(100, 150, 200).withAlpha(0.5f);
    CHECK(c.r == 100);
    CHECK(c.g == 150);
    CHECK(c.b == 200);
    CHECK(c.a == 0.5f);
}

TEST_CASE("Color: lighten() blends toward white", "[color]") {
    auto base = Color::rgb(100, 100, 100);
    auto half = base.lighten(0.5f);
    CHECK(half.r == 177); // 100 + (255-100)*0.5 = 177.5 -> truncates
    CHECK(half.g == 177);
    CHECK(half.b == 177);

    auto full = base.lighten(1.0f);
    CHECK(full.r == 255);
    CHECK(full.g == 255);
    CHECK(full.b == 255);

    auto none = base.lighten(0.0f);
    CHECK(none.r == 100);
}

TEST_CASE("Color: darken() blends toward black", "[color]") {
    auto base = Color::rgb(100, 100, 100);
    auto half = base.darken(0.5f);
    CHECK(half.r == 50);

    auto full = base.darken(1.0f);
    CHECK(full.r == 0);
    CHECK(full.g == 0);
    CHECK(full.b == 0);
}

TEST_CASE("Color: lighten()/darken() clamp amount to [0,1]", "[color]") {
    auto base = Color::rgb(100, 100, 100);
    CHECK(base.lighten(5.0f).r == 255);
    CHECK(base.lighten(-5.0f).r == 100);
    CHECK(base.darken(5.0f).r == 0);
    CHECK(base.darken(-5.0f).r == 100);
}

TEST_CASE("Color: lighten()/darken() preserve alpha", "[color]") {
    auto base = Color::rgba(100, 100, 100, 0.3f);
    CHECK(base.lighten(0.5f).a == 0.3f);
    CHECK(base.darken(0.5f).a == 0.3f);
}

TEST_CASE("Color: equality", "[color]") {
    CHECK(Color::rgb(1, 2, 3) == Color::rgb(1, 2, 3));
    CHECK_FALSE(Color::rgb(1, 2, 3) == Color::rgb(1, 2, 4));
    CHECK_FALSE(Color::rgba(1, 2, 3, 1.0f) == Color::rgba(1, 2, 3, 0.5f));
}
