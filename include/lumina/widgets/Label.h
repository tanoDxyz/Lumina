//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_LABEL_H
#define PROJECT_LABEL_H
#include <string>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // Plain text display -- formalizes the pattern used ad hoc for
    // #click-count/#counter/item text into a real widget. Renders to a
    // <span>. No events; if it needs to be clickable, that's Button's job.
    class Label {
        public:
            Label(std::string id, std::string text);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Label();

            const std::string& getText() const { return text; }
            Label& setText(std::string newText);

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
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_LABEL_H
