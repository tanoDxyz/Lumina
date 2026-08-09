//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_IMAGE_H
#define PROJECT_IMAGE_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // Renders to <img src="..." alt="...">. `src` is written verbatim into
    // the attribute (escaped for the HTML attribute context, not
    // URL-validated) -- passing untrusted user input as `src` is the
    // caller's own responsibility to sanitize, the same trust boundary
    // every other widget draws around its own string inputs.
    class Image {
        public:
            Image(std::string id, std::string src, std::string alt = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Image();

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string src;
            std::string alt;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_IMAGE_H
