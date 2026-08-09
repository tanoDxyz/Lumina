//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_PRESETS_H
#define PROJECT_PRESETS_H
#include "lumina/style/Style.h"
#include "lumina/style/Theme.h"

namespace lumina::style::presets {
    // Shared look for interactive controls (buttons, the picker): surface
    // background, a subtle border, rounded corners, comfortable padding --
    // every value read from `theme`, none hardcoded. Callers that need a
    // variation (e.g. a button's accent-colored border) start from this and
    // override the one field that differs, rather than duplicating the
    // whole thing -- see examples/ (e.g. button_example.cpp) for the
    // pattern.
    //
    Style control(const Theme& theme);

    // Shared look for non-interactive "surface" content -- a card-like
    // panel sitting above the page background: surface background, subtle
    // border, rounded corners. No padding set here (unlike control()) --
    // the right padding differs enough between callers (a small item card
    // vs. a table) that it's not worth guessing a shared default; set
    // style().padding after calling this if the caller wants one.
    Style surface(const Theme& theme);
} // presets
// style
// lumina

#endif //PROJECT_PRESETS_H
