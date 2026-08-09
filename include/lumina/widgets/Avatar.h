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
    // A small circular identity marker. Renders either an image (once
    // setImage() is called) or plain text -- typically one or two
    // initials, though nothing enforces that -- centered inside a fixed-
    // size circle. Same "developers reach for this by name" reasoning as
    // Badge/Switch/Card: functionally just a styled, fixed-aspect <div>,
    // but worth its own widget for the default look it bakes in.
    class Avatar {
        public:
            explicit Avatar(std::string id, std::string text = {}, float sizePx = 40.0f);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Avatar();

            // Switches this avatar to render `src` as an image (object-fit:
            // cover, so it fills the circle regardless of its own aspect
            // ratio) instead of `text`. Same escaping/trust boundary as
            // Image::src -- see its doc comment.
            Avatar& setImage(std::string src);
            Avatar& setText(std::string newText) { text = std::move(newText); return *this; }

            // `style().background`, if set, becomes the circle's fallback
            // color (visible only while no image is set); `style().
            // textColor` colors the initials text.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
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
