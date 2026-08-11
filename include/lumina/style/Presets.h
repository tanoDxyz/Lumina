//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_PRESETS_H
#define PROJECT_PRESETS_H
#include "lumina/style/Style.h"
#include "lumina/style/Theme.h"

namespace lumina::style::presets {
    // Shared look for interactive controls (buttons, picker): surface
    // background, subtle border, rounded corners, padding -- all read from
    // `theme`. Callers needing a variation should start from this and
    // override the one differing field (see examples/button_example.cpp).
    Style control(const Theme& theme);

    // Shared look for non-interactive "surface" content -- a card-like
    // panel above the page background: surface background, subtle border,
    // rounded corners. No padding (unlike control()) -- differs too much
    // between callers to guess; set style().padding after if needed.
    Style surface(const Theme& theme);
} // presets
// style
// lumina

#endif //PROJECT_PRESETS_H
