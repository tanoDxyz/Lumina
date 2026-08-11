//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_AVATAR_H
#define PROJECT_AVATAR_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A small circular identity marker. Renders an image (once setImage()
    // is called) or plain text -- typically initials -- centered in a
    // fixed-size circle. Functionally just a styled <div>, but worth its
    // own widget for the default look, like Badge/Switch/Card.
    class Avatar {
        public:
            explicit Avatar(std::string id, std::string text = {}, float sizePx = 40.0f);

            // Auto-attaches to the enclosing builder scope, same as
            // Button::~Button().
            ~Avatar();

            // Switches this avatar to render `src` as an image (object-fit:
            // cover, filling the circle regardless of aspect ratio)
            // instead of `text`. Same trust boundary as Image::src.
            Avatar& setImage(std::string src);
            Avatar& setText(std::string newText) { text = std::move(newText); return *this; }

            // `style().background`, if set, is the circle's fallback color
            // (visible only when no image is set); `style().textColor`
            // colors the initials text.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string text;
            std::string imageSrc;
            float sizePx;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_AVATAR_H
