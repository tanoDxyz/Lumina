//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_SWITCH_H
#define PROJECT_SWITCH_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A toggle switch -- semantically identical to Checkbox (same
    // <input type="checkbox">, same "true"/"false" value reporting) but
    // rendered as a pill-shaped track/thumb. Kept as its own class since
    // most toolkits expose Switch as a distinct control by name.
    class Switch {
        public:
            Switch(std::string id, std::string label, bool checked = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Switch();

            bool isChecked() const { return checked; }
            Switch& setChecked(bool value) { checked = value; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the <label> (root
            // element), same as style().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this switch's id --
            // see Button::on()'s doc comment.
            Switch& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            Switch& onChange(lumina::core::EventRouter::Handler handler) {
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

#endif //PROJECT_SWITCH_H
