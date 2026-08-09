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
    // its content on "change" (i.e. once the field loses focus or Enter is
    // pressed), not on every keystroke -- an "input" event would report
    // live as the user types, at the cost of one message per keystroke;
    // "change" is the deliberate choice to keep this consistent with every
    // other widget's report-on-commit behavior.
    //
    // build() opts this node into the diff engine's value-patching path
    // (VNode::setOwnValue) -- an unrelated re-render (some other state
    // changing, a Theme switch) patches this field's style/value in place
    // rather than destroying and recreating the DOM node, so focus and any
    // uncommitted keystrokes survive it. What's *not* solved: if the
    // server-side value genuinely changes while this exact field is
    // focused and mid-edit (e.g. another connection edits the same
    // server-side field), the new value still overwrites whatever the
    // user was typing -- an inherent conflict in a server-authoritative
    // model, not something patch granularity alone can resolve.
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
