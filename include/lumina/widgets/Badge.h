//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_BADGE_H
#define PROJECT_BADGE_H
#include <string>
#include <utility>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A small pill-shaped status/count indicator. Renders to <span>; not
    // structurally different from Label, but its own widget because its
    // default look (compact, rounded, small text) is what "badge"
    // implies by name.
    class Badge {
        public:
            Badge(std::string id, std::string text);

            // Auto-attaches to the enclosing builder scope, same as
            // Button::~Button().
            ~Badge();

            Badge& setText(std::string newText) { text = std::move(newText); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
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

#endif //PROJECT_BADGE_H
