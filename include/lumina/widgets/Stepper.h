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
    // connected by lines, each in one of three visual states (done /
    // current / upcoming) derived purely from where `currentStepId` sits
    // in the step list. Server-driven like everything else: the
    // application owns which step is current (typically a
    // State<std::string>), rebuilds the Stepper fresh each render, and
    // clicking a *done* step (see onClick()'s own doc comment for why
    // only done steps are clickable) reports back for the application to
    // act on.
    //
    // Step state is a linear derivation, not per-step data the caller
    // sets directly: a step earlier in the list than `currentStepId` is
    // Done, the one matching it is Current, everything after is
    // Upcoming. This models the common "can't skip ahead, can revisit
    // what's done" wizard shape -- it does not support marking a step
    // done out of order or skipping one, which is a deliberate scope
    // limit, not an oversight.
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

            // The derived state for `stepId`, per this class's own doc
            // comment -- Upcoming if `stepId` isn't found at all (a
            // caller mistake, same "not an error" stance Chart's own
            // out-of-range handling takes elsewhere in this catalog).
            State stateOf(const std::string& stepId) const;

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a *Done* step's circle is clicked; `value` is
            // that step's id. Current and Upcoming steps render as plain,
            // non-interactive markup -- not a disabled-but-present
            // button -- since "revisit something already completed" is
            // the only jump this widget models (see this class's own top
            // comment); nothing is sent to the client that would make an
            // Upcoming step look clickable.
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
