//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_SPINNER_H
#define PROJECT_SPINNER_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A small rotating loading indicator. Renders to a <div> whose inline
    // style references a `lumina-spin` CSS animation -- the @keyframes
    // rule itself lives once in www/index.html's stylesheet (inline style
    // can express *using* an animation, never *defining* its keyframes).
    // `style().border` sets the ring's color/thickness; a sensible default
    // (2px, current text color) applies if unset.
    class Spinner {
        public:
            explicit Spinner(std::string id, float sizePx = 24.0f);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Spinner();

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            float sizePx;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_SPINNER_H
