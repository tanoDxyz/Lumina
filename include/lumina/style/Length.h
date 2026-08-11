//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_LENGTH_H
#define PROJECT_LENGTH_H
#include <format>
#include <string>

namespace lumina::style {
    // A CSS length value for Style::width/height: a fixed pixel size, a
    // percentage, or `auto` (explicit auto only matters when overriding a
    // value set earlier; leaving width/height unset does the same thing
    // otherwise). Not a general CSS <length-percentage> -- no vw/vh/em/
    // calc(); use Style::rawCss for anything beyond these three.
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
