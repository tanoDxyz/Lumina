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
    // buildDemoTree() in main.cpp) -- not via CSS custom properties/
    // `var(...)` indirection. That's a deliberate simplification: Lumina
    // already has a working "rebuild the tree, diff, broadcast only what
    // changed" pipeline (see State<T>/diffTrees) for reacting to any state
    // change, theme included, so there's no need for a second,
    // CSS-variable-based mechanism to get runtime theme switching --
    // switching Theme and re-running buildDemoTree() gets the same result
    // through the pipeline that already exists.
    struct Theme {
        Color primary = Color::rgb(0xee, 0xae, 0x5c);
        Color background = Color::rgb(0x12, 0x16, 0x1a);
        Color surface = Color::rgb(0x1c, 0x21, 0x26);
        Color text = Color::rgb(0xe9, 0xeb, 0xe6);
        Color textMuted = Color::rgb(0xa7, 0xaf, 0xa6);
        Color borderColor = Color::rgb(0x3a, 0x40, 0x48);

        // Status/semantic colors -- the themed alternative to a widget
        // hardcoding "red means danger" as a color literal, which is
        // exactly the kind of thing this struct exists to prevent
        // elsewhere (see primary/background/... above). Pick these, not
        // a raw Color::rgb(...), for a destructive button's accent, a
        // validation-error message, a "saved" toast, and so on -- derive
        // hover/pressed/disabled variants from them via Color::lighten()/
        // darken()/withAlpha() rather than adding yet more fields here.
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
