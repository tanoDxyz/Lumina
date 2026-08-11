//
// Created by syed tanveer hussain on 08/08/2026.
//

#ifndef PROJECT_DATEPICKER_H
#define PROJECT_DATEPICKER_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A calendar date field, rendering to <input type="date">. `value`/
    // `min`/`max` are plain ISO-8601 strings ("YYYY-MM-DD"), the same
    // format the HTML input uses, so there's no parsing either side --
    // a caller wanting a real date does its own std::chrono conversion.
    // Empty min/max means "no bound", matching TextInput's empty-
    // placeholder convention instead of a separate optional<T>.
    //
    // Same "change"-not-"input", setOwnValue patch-in-place behavior as
    // TextInput, so focus/in-progress edits survive an unrelated re-render.
    class DatePicker {
        public:
            DatePicker(std::string id, std::string value = {}, std::string min = {}, std::string max = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~DatePicker();

            const std::string& getValue() const { return value; }
            DatePicker& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // -- see Button::on()'s doc comment.
            DatePicker& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            DatePicker& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string value;
            std::string min;
            std::string max;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_DATEPICKER_H
