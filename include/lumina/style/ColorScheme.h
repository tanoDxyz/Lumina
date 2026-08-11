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
    // calendar/clock icon) needs to match their actual background -- see
    // DatePicker.cpp for why the inherited OS-driven default can disagree.
    //
    // Uses standard luma weighting (0.299/0.587/0.114, JPEG-style), not
    // true perceptual luminance -- good enough for a binary light/dark
    // call.
    //
    // Returns an empty string when `background` is unset, leaving the
    // inherited `color-scheme` alone.
    inline std::string colorSchemeFor(const std::optional<Color>& background) {
        if (!background) return {};
        const double luma = 0.299 * background->r + 0.587 * background->g + 0.114 * background->b;
        return luma > 128.0 ? "color-scheme:light;" : "color-scheme:dark;";
    }
} // style
// lumina

#endif //PROJECT_COLORSCHEME_H
