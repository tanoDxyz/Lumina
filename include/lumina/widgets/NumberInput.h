//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_NUMBERINPUT_H
#define PROJECT_NUMBERINPUT_H
#include <optional>
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A numeric field with optional min/max/step, rendering to
    // <input type="number">. Reports its value as a string, same as
    // Slider -- parse it yourself (std::stod etc.). Same "change"-not-
    // "input" timing and VNode::setOwnValue patch-in-place behavior as
    // TextInput -- see its doc comment.
    class NumberInput {
        public:
            NumberInput(std::string id, double value, std::optional<double> min = std::nullopt,
                        std::optional<double> max = std::nullopt, double step = 1.0);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~NumberInput();

            double getValue() const { return value; }
            NumberInput& setValue(double newValue) { value = newValue; return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this field's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            NumberInput& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            NumberInput& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            double value;
            std::optional<double> min;
            std::optional<double> max;
            double step;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_NUMBERINPUT_H
