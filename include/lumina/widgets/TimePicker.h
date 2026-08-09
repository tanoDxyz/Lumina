//
// Created by syed tanveer hussain on 08/08/2026.
//

#ifndef PROJECT_TIMEPICKER_H
#define PROJECT_TIMEPICKER_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A clock-time field, rendering to <input type="time">. `value` is a
    // plain "HH:MM" (24-hour) string -- the exact format the HTML time
    // input itself uses, so there's no parsing on either side of the wire;
    // a caller wanting a real time type does its own std::chrono
    // conversion at the edges, same reasoning as DatePicker's own value.
    //
    // Same "change"-not-"input", VNode::setOwnValue patch-in-place
    // behavior as TextInput -- see its own doc comment for why.
    class TimePicker {
        public:
            explicit TimePicker(std::string id, std::string value = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~TimePicker();

            const std::string& getValue() const { return value; }
            TimePicker& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            TimePicker& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            TimePicker& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string value;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TIMEPICKER_H
