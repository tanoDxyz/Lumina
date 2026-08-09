//
// Created by syed tanveer hussain on 08/08/2026.
//

#ifndef PROJECT_COLORSCHEME_H
#define PROJECT_COLORSCHEME_H
#include <optional>
#include <string>

#include "lumina/style/Color.h"

namespace lumina::style {
    // A CSS `color-scheme:...;` declaration inferred from `background`,
    // for widgets whose native browser chrome (DatePicker/TimePicker's
    // calendar/clock icon and popup, today) needs to match whatever
    // background they actually ended up with -- see DatePicker.cpp's own
    // doc comment for the full "why" (an app with its own separate theme
    // switch can leave the inherited, OS-driven `color-scheme` disagreeing
    // with this element's real background).
    //
    // Standard relative-luminance-ish luma weighting (0.299/0.587/0.114 --
    // the same weights broadcast/JPEG luma uses), not true perceptual
    // luminance (which involves gamma correction) -- good enough for a
    // binary light/dark call on an arbitrary background color, not worth
    // the extra math for this.
    //
    // Returns an empty string when `background` is unset -- correctly a
    // no-op, leaving whatever `color-scheme` this element would otherwise
    // inherit (the OS-driven :root default, for an unstyled field) alone.
    inline std::string colorSchemeFor(const std::optional<Color>& background) {
        if (!background) return {};
        const double luma = 0.299 * background->r + 0.587 * background->g + 0.114 * background->b;
        return luma > 128.0 ? "color-scheme:light;" : "color-scheme:dark;";
    }
} // style
// lumina

#endif //PROJECT_COLORSCHEME_H
