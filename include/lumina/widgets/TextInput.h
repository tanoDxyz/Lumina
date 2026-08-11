//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_TEXTINPUT_H
#define PROJECT_TEXTINPUT_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A single-line text field. Renders to <input type="text">. Reports
    // its content on "change" (focus loss or Enter), not every keystroke
    // -- consistent with other widgets' report-on-commit behavior.
    //
    // build() opts into the diff engine's value-patching path
    // (VNode::setOwnValue): an unrelated re-render patches style/value in
    // place instead of recreating the node, so focus and uncommitted
    // keystrokes survive. Not solved: if the server-side value changes
    // while this field is focused and mid-edit, the new value still
    // overwrites what the user was typing -- inherent to a
    // server-authoritative model.
    class TextInput {
        public:
            TextInput(std::string id, std::string value = {}, std::string placeholder = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~TextInput();

            const std::string& getValue() const { return value; }
            TextInput& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            TextInput& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            TextInput& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string value;
            std::string placeholder;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TEXTINPUT_H
