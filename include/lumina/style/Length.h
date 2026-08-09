//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_LENGTH_H
#define PROJECT_LENGTH_H
#include <format>
#include <string>

namespace lumina::style {
    // A CSS length value for Style::width/height -- covers the handful of
    // forms Lumina's widgets are expected to need: a fixed pixel size, a
    // percentage of the containing block, or the CSS default (`auto`,
    // meaning "don't constrain it -- let content or the flex context
    // decide," the same thing leaving width/height unset entirely already
    // does; explicit auto only matters when overriding a value a caller
    // set earlier). Deliberately not a general CSS <length-percentage> --
    // no vw/vh/em/calc()/... -- Style::rawCss remains the escape hatch
    // for anything beyond these three, the same role it plays everywhere
    // else in Style (see its own doc comment on rawCss).
    class Length {
        public:
            static Length px(float value) { return Length(Unit::Px, value); }
            static Length percent(float value) { return Length(Unit::Percent, value); }
            static Length autoSize() { return Length(Unit::Auto, 0); }

            bool operator==(const Length&) const = default;

            std::string toCss() const {
                switch (unit) {
                    case Unit::Px:      return std::format("{}px", value);
                    case Unit::Percent: return std::format("{}%", value);
                    case Unit::Auto:    return "auto";
                }
                return "auto"; // unreachable for a valid enum value
            }

        private:
            enum class Unit { Px, Percent, Auto };
            Length(Unit unit, float value) : unit(unit), value(value) {}

            Unit unit;
            float value;
    };
} // style
// lumina

#endif //PROJECT_LENGTH_H
