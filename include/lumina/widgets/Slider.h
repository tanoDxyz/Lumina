//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_SLIDER_H
#define PROJECT_SLIDER_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A range slider. Renders to <input type="range">. Reports its numeric
    // value as a string on change -- handlers parse it themselves (e.g.
    // via std::stod), the same way NumberInput's value works. Also opts
    // into VNode::setOwnValue's patch-in-place behavior, same as
    // TextInput -- see its doc comment.
    class Slider {
        public:
            Slider(std::string id, double min, double max, double value, double step = 1.0);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Slider();

            double getValue() const { return value; }
            Slider& setValue(double newValue) { value = newValue; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this slider's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            Slider& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            Slider& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            double min;
            double max;
            double value;
            double step;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_SLIDER_H
