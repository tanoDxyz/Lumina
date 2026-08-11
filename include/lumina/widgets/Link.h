//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_LINK_H
#define PROJECT_LINK_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A plain hyperlink -- renders to <a href="...">text</a>. A real,
    // ordinary navigation, not reported as a Lumina event: deliberate,
    // since a link takes the browser away from the app anyway.
    //
    // `href` is escaped against breaking out of the attribute but not
    // scheme-validated -- a `javascript:` URL would work as one. Don't
    // pass unsanitized user input as `href`.
    class Link {
        public:
            Link(std::string id, std::string text, std::string href);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Link();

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
            std::string href;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_LINK_H
