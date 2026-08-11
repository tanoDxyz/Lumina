//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_STEPPER_H
#define PROJECT_STEPPER_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A numbered step indicator for multi-step forms/wizards -- circles
    // connected by lines, each Done/Current/Upcoming based on where
    // `currentStepId` sits in the step list. The application owns which
    // step is current (typically a State<std::string>) and rebuilds the
    // Stepper each render; clicking a Done step reports back.
    //
    // Step state is derived, not caller-set per step: steps before
    // `currentStepId` are Done, the matching one is Current, the rest are
    // Upcoming. This models "can't skip ahead, can revisit what's done" --
    // marking a step done out of order isn't supported, by design.
    class Stepper {
        public:
            enum class State { Upcoming, Current, Done };

            struct Step {
                std::string id;
                std::string label;
            };

            Stepper(std::string id, std::vector<Step> steps, std::string currentStepId);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Stepper();

            // The derived state for `stepId` -- Upcoming if `stepId`
            // isn't found (not treated as an error).
            State stateOf(const std::string& stepId) const;

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a Done step's circle is clicked; `value` is that
            // step's id. Current/Upcoming steps render as plain,
            // non-interactive markup, not a disabled button.
            Stepper& onClick(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<Step> steps;
            std::string currentStepId;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_STEPPER_H
