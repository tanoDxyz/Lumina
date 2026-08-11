//
// Created by syed tanveer hussain on 08/08/2026.
//

#ifndef PROJECT_COLORPICKER_H
#define PROJECT_COLORPICKER_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A color swatch field, rendering to <input type="color">. `value` is
    // a plain "#rrggbb" hex string, the same format the HTML input itself
    // uses, so no parsing is needed and no dependency on Color here.
    //
    // Same "change"-not-"input", setOwnValue patch-in-place behavior as
    // TextInput. Unlike TextInput/DatePicker/TimePicker, it gets its own
    // default sizing (`.lumina-colorpicker`) since a color swatch renders
    // as a small square, not a text box.
    class ColorPicker {
        public:
            explicit ColorPicker(std::string id, std::string value = "#000000");

            // See Button::~Button()'s doc comment -- same mechanism.
            ~ColorPicker();

            const std::string& getValue() const { return value; }
            ColorPicker& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // -- see Button::on()'s doc comment.
            ColorPicker& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            ColorPicker& onChange(lumina::core::EventRouter::Handler handler) {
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

#endif //PROJECT_COLORPICKER_H
