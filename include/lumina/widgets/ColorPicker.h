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
    // a plain "#rrggbb" hex string -- the exact format the HTML color
    // input itself uses (see lumina::style::Color::toCss() for the same
    // format elsewhere in this codebase), so no parsing on either side of
    // the wire and no dependency on Color here.
    //
    // Same "change"-not-"input", VNode::setOwnValue patch-in-place
    // behavior as TextInput -- see its own doc comment for why. Unlike
    // TextInput/DatePicker/TimePicker, this one *does* get its own default
    // sizing in www/index.html (`.lumina-colorpicker`, not `.lumina-
    // input`) -- a color swatch renders as a small square, not a text box,
    // so reusing the text-field padding/border look here would just look
    // wrong regardless of theme.
    class ColorPicker {
        public:
            explicit ColorPicker(std::string id, std::string value = "#000000");

            // See Button::~Button()'s doc comment -- same mechanism.
            ~ColorPicker();

            const std::string& getValue() const { return value; }
            ColorPicker& setValue(std::string newValue) { value = std::move(newValue); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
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
