//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_CHECKBOX_H
#define PROJECT_CHECKBOX_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A labeled checkbox. Renders to <label><input type="checkbox">text
    // </label>, so clicking the label text toggles it too. Reports
    // "true"/"false" on change -- readValue() in www/index.html reads
    // `.checked` for checkboxes, since a checkbox's own `.value` is
    // always the fixed string "on".
    class Checkbox {
        public:
            Checkbox(std::string id, std::string label, bool checked = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Checkbox();

            bool isChecked() const { return checked; }
            Checkbox& setChecked(bool value) { checked = value; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            // Applied to the <label> (root element), same as style().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this checkbox's own
            // id -- see Button::on()'s doc comment.
            Checkbox& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            Checkbox& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string label;
            bool checked;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_CHECKBOX_H
