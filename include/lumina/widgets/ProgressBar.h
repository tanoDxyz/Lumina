//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_PROGRESSBAR_H
#define PROJECT_PROGRESSBAR_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A determinate linear progress bar: a rounded track with a filled
    // portion sized by `value`. Purely a display widget -- like Badge/
    // Spinner, it reports no events of its own; the server drives `value`
    // via whatever State<T> the application wires it to and calls build()
    // again, same as everything else.
    //
    // `style().textColor`, if set, becomes the fill's color (same
    // accent-via-textColor convention Spinner uses); `style().background`,
    // if set, becomes the track's color. Both fall back to sensible
    // defaults (currentColor fill, a faint neutral track) if unset.
    class ProgressBar {
        public:
            // `value` is expected in [0, 1] -- an out-of-range value is a
            // caller mistake (same trust level as Table's unvalidated cell
            // counts), but the rendered fill width is still clamped to
            // [0%, 100%] so a stray value can't visually overflow the
            // track.
            explicit ProgressBar(std::string id, double value = 0.0, float heightPx = 8.0f);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~ProgressBar();

            double getValue() const { return value; }
            ProgressBar& setValue(double newValue) { value = newValue; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            double value;
            float heightPx;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_PROGRESSBAR_H
