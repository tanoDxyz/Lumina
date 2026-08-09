//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_EDGEINSETS_H
#define PROJECT_EDGEINSETS_H

namespace lumina::style {
    // Space on each of the four edges -- the shape padding and margin both
    // share. Note what's *not* here: no Size/Rect/Constraints. Those
    // existed only for the retired custom-paint pipeline's own measure/
    // layout pass (see git history / lumina-ui-architecture.md for that
    // design) -- layout is the browser's job again under the CSS-backed
    // model, so there's nothing here to compute a box's own size from.
    struct EdgeInsets {
        float top = 0;
        float right = 0;
        float bottom = 0;
        float left = 0;

        static EdgeInsets all(float value) { return {value, value, value, value}; }
        static EdgeInsets symmetric(float vertical, float horizontal) {
            return {vertical, horizontal, vertical, horizontal};
        }

        bool isZero() const { return top == 0 && right == 0 && bottom == 0 && left == 0; }
    };
} // style
// lumina

#endif //PROJECT_EDGEINSETS_H
