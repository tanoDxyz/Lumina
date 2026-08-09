//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_DIVIDER_H
#define PROJECT_DIVIDER_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A thin horizontal rule separating sections. Renders to a 1px-tall
    // <div>, not <hr> -- deliberately: <hr>'s default rendering (border vs.
    // background, exact thickness) is inconsistent enough across browsers
    // that reaching for a plain div with a background color is the more
    // predictable choice. Style's `background` is the line's color;
    // `margin` controls the gap above/below it.
    class Divider {
        public:
            explicit Divider(std::string id);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Divider();

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_DIVIDER_H
