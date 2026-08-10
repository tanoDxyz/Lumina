#include "lumina/style/Style.h"

#include <catch2/catch_test_macros.hpp>

using namespace lumina::style;

TEST_CASE("Length: px/percent/auto render correctly", "[style][length]") {
    CHECK(Length::px(160).toCss() == "160px");
    CHECK(Length::percent(50).toCss() == "50%");
    CHECK(Length::autoSize().toCss() == "auto");
}

TEST_CASE("EdgeInsets: all() sets every side equally", "[style][edgeinsets]") {
    auto insets = EdgeInsets::all(8);
    CHECK(insets.top == 8);
    CHECK(insets.right == 8);
    CHECK(insets.bottom == 8);
    CHECK(insets.left == 8);
    CHECK_FALSE(insets.isZero());
}

TEST_CASE("EdgeInsets: symmetric() sets vertical/horizontal pairs", "[style][edgeinsets]") {
    auto insets = EdgeInsets::symmetric(6, 16);
    CHECK(insets.top == 6);
    CHECK(insets.bottom == 6);
    CHECK(insets.left == 16);
    CHECK(insets.right == 16);
}

TEST_CASE("EdgeInsets: default-constructed is zero", "[style][edgeinsets]") {
    CHECK(EdgeInsets{}.isZero());
}

TEST_CASE("Style::toCss: an all-default Style produces an empty string", "[style]") {
    CHECK(toCss(Style{}).empty());
}

TEST_CASE("Style::toCss: background", "[style]") {
    Style s;
    s.background = Color::rgb(30, 30, 30);
    CHECK(toCss(s) == "background-color:rgba(30,30,30,1);");
}

TEST_CASE("Style::toCss: border defaults to solid, backward-compatible 2-field init", "[style]") {
    Style s;
    s.border = Border{2.0f, Color::rgb(255, 0, 0)};
    CHECK(toCss(s) == "border:2px solid rgba(255,0,0,1);");
}

TEST_CASE("Style::toCss: border styles", "[style]") {
    Style dashed;
    dashed.border = Border{1.5f, Color::rgb(0, 0, 255), BorderStyle::Dashed};
    CHECK(toCss(dashed) == "border:1.5px dashed rgba(0,0,255,1);");

    Style dotted;
    dotted.border = Border{1.0f, Color::rgb(0, 255, 0), BorderStyle::Dotted};
    CHECK(toCss(dotted).find("dotted") != std::string::npos);

    Style none;
    none.border = Border{1.0f, Color::rgb(0, 0, 0), BorderStyle::None};
    CHECK(toCss(none).find("border:1px none") != std::string::npos);
}

TEST_CASE("Style::toCss: cornerRadius only emitted when > 0", "[style]") {
    Style zero;
    zero.cornerRadius = 0;
    CHECK(toCss(zero).empty());

    Style set;
    set.cornerRadius = 8;
    CHECK(toCss(set) == "border-radius:8px;");
}

TEST_CASE("Style::toCss: elevation unset, 0, or negative emits no shadow", "[style]") {
    Style unset;
    CHECK(toCss(unset).empty());

    Style zero;
    zero.elevation = 0;
    CHECK(toCss(zero).empty());

    // Negative doesn't have a sensible physical meaning ("how high off
    // the page") the way an out-of-range positive value at least has a
    // clear intent ("as high as this scale goes") -- treated the same as
    // 0/unset rather than clamped up to level 1.
    Style negative;
    negative.elevation = -3;
    CHECK(toCss(negative).empty());
}

TEST_CASE("Style::toCss: elevation 1-5 emit progressively larger box-shadows", "[style]") {
    std::string previousShadow;
    for (int level = 1; level <= 5; ++level) {
        Style s;
        s.elevation = level;
        const std::string css = toCss(s);
        CHECK(css.starts_with("box-shadow:"));
        CHECK(css != previousShadow); // each level renders a distinct shadow
        previousShadow = css;
    }
}

TEST_CASE("Style::toCss: an elevation past the top of the scale clamps to level 5", "[style]") {
    Style over;
    over.elevation = 99;
    Style atFive;
    atFive.elevation = 5;
    CHECK(toCss(over) == toCss(atFive));
}

TEST_CASE("Style::toCss: width/height", "[style]") {
    Style s;
    s.width = Length::px(160);
    s.height = Length::percent(50);
    CHECK(toCss(s) == "width:160px;height:50%;");
}

TEST_CASE("Style::toCss: typography fields", "[style]") {
    Style s;
    s.fontFamily = "monospace";
    s.fontSize = 14;
    s.fontWeight = FontWeight::Bold;
    s.textColor = Color::rgb(255, 255, 255);
    const std::string css = toCss(s);
    CHECK(css.find("font-family:monospace;") != std::string::npos);
    CHECK(css.find("font-size:14px;") != std::string::npos);
    CHECK(css.find("font-weight:700;") != std::string::npos);
    CHECK(css.find("color:rgba(255,255,255,1);") != std::string::npos);
}

TEST_CASE("Style::toCss: padding/margin use the CSS clockwise-from-top order", "[style]") {
    Style s;
    s.padding = EdgeInsets{1, 2, 3, 4};
    CHECK(toCss(s) == "padding:1px 2px 3px 4px;");
}

TEST_CASE("Style::toCss: flex container properties", "[style]") {
    Style s;
    s.gap = 12;
    s.alignItems = Align::Center;
    s.justifyContent = Align::SpaceBetween;
    s.flexWrap = FlexWrap::Wrap;
    s.alignContent = Align::SpaceEvenly;
    const std::string css = toCss(s);
    CHECK(css.find("gap:12px;") != std::string::npos);
    CHECK(css.find("align-items:center;") != std::string::npos);
    CHECK(css.find("justify-content:space-between;") != std::string::npos);
    CHECK(css.find("flex-wrap:wrap;") != std::string::npos);
    CHECK(css.find("align-content:space-evenly;") != std::string::npos);
}

TEST_CASE("Style::toCss: flex item properties", "[style]") {
    Style s;
    s.flexGrow = 1;
    s.flexShrink = 0;
    s.flexBasis = Length::px(100);
    s.alignSelf = Align::End;
    s.order = -1;
    const std::string css = toCss(s);
    CHECK(css.find("flex-grow:1;") != std::string::npos);
    CHECK(css.find("flex-basis:100px;") != std::string::npos);
    CHECK(css.find("align-self:flex-end;") != std::string::npos);
    CHECK(css.find("order:-1;") != std::string::npos);
}

TEST_CASE("Style::toCss: rawCss is appended verbatim, last", "[style]") {
    Style s;
    s.background = Color::rgb(1, 2, 3);
    s.rawCss = "custom-prop:value;";
    const std::string css = toCss(s);
    CHECK(css.starts_with("background-color:"));
    CHECK(css.ends_with("custom-prop:value;"));
}

TEST_CASE("Style::toCss: Align full keyword set", "[style]") {
    auto justifyOnly = [](Align a) {
        Style s;
        s.justifyContent = a;
        return toCss(s);
    };
    CHECK(justifyOnly(Align::Start) == "justify-content:flex-start;");
    CHECK(justifyOnly(Align::Center) == "justify-content:center;");
    CHECK(justifyOnly(Align::End) == "justify-content:flex-end;");
    CHECK(justifyOnly(Align::Stretch) == "justify-content:stretch;");
    CHECK(justifyOnly(Align::SpaceBetween) == "justify-content:space-between;");
    CHECK(justifyOnly(Align::SpaceAround) == "justify-content:space-around;");
    CHECK(justifyOnly(Align::SpaceEvenly) == "justify-content:space-evenly;");
}

TEST_CASE("Style::toCss: FlexWrap keyword set", "[style]") {
    auto wrapOnly = [](FlexWrap w) {
        Style s;
        s.flexWrap = w;
        return toCss(s);
    };
    CHECK(wrapOnly(FlexWrap::NoWrap) == "flex-wrap:nowrap;");
    CHECK(wrapOnly(FlexWrap::Wrap) == "flex-wrap:wrap;");
    CHECK(wrapOnly(FlexWrap::WrapReverse) == "flex-wrap:wrap-reverse;");
}
