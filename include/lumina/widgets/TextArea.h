//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_TEXTAREA_H
#define PROJECT_TEXTAREA_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A multi-line text field. Renders to <textarea>. Same "change", not
    // "input", event timing as TextInput, and the same VNode::setOwnValue
    // opt-in to patch-in-place rather than replace-on-any-change -- see
    // TextInput's doc comment for the full explanation and its remaining
    // caveat.
    class TextArea {
        public:
            TextArea(std::string id, std::string value = {}, int rows = 4);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~TextArea();

            const std::string& getValue() const { return value; }
            TextArea& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            TextArea& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            TextArea& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string value;
            int rows;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TEXTAREA_H
