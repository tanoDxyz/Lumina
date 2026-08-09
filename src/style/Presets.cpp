//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/style/Presets.h"

namespace lumina::style::presets {
    Style control(const Theme& theme) {
        Style s;
        s.background = theme.surface;
        s.textColor = theme.text;
        s.border = Border{1.0f, theme.borderColor};
        s.cornerRadius = 6;
        s.padding = EdgeInsets::symmetric(8, 16);
        return s;
    }

    Style surface(const Theme& theme) {
        Style s;
        s.background = theme.surface;
        s.textColor = theme.text;
        s.border = Border{1.0f, theme.borderColor};
        s.cornerRadius = 6;
        return s;
    }
} // presets
// style
// lumina
