//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_THEME_H
#define PROJECT_THEME_H
#include "lumina/style/Color.h"

#include <string>

namespace lumina::style {
    // A small named palette + base typography, applied by reading its
    // fields directly when building each widget's Style (see
    // buildDemoTree() in main.cpp) -- not via CSS `var(...)` indirection.
    // Lumina already has a rebuild/diff/broadcast pipeline (State<T>/
    // diffTrees) for reacting to any state change, theme included, so
    // switching Theme and re-running buildDemoTree() gets runtime theme
    // switching for free without a CSS-variable mechanism.
    struct Theme {
        Color primary = Color::rgb(0xee, 0xae, 0x5c);
        Color background = Color::rgb(0x12, 0x16, 0x1a);
        Color surface = Color::rgb(0x1c, 0x21, 0x26);
        Color text = Color::rgb(0xe9, 0xeb, 0xe6);
        Color textMuted = Color::rgb(0xa7, 0xaf, 0xa6);
        Color borderColor = Color::rgb(0x3a, 0x40, 0x48);

        // Status/semantic colors -- the themed alternative to hardcoding
        // "red means danger" as a literal. Use these for a destructive
        // button's accent, a validation error, a "saved" toast, etc.;
        // derive hover/pressed/disabled variants via Color::lighten()/
        // darken()/withAlpha() rather than adding more fields.
        Color success = Color::rgb(0x5c, 0xb8, 0x5c);
        Color warning = Color::rgb(0xe0, 0xc0, 0x4a);
        Color danger = Color::rgb(0xe0, 0x5a, 0x5a);
        Color info = Color::rgb(0x5a, 0x9c, 0xe0);

        std::string fontFamily = "system-ui, sans-serif";
        float baseFontSize = 16.0f;
    };
} // style
// lumina

#endif //PROJECT_THEME_H
