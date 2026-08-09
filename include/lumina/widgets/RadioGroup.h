//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_RADIOGROUP_H
#define PROJECT_RADIOGROUP_H
#include <string>
#include <utility>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A set of mutually-exclusive radio options. Renders to a <div> of
    // <label><input type="radio">...</label> pairs sharing one `name` (so
    // the browser enforces exclusivity natively).
    //
    // Every radio input reports the SAME target -- this group's own id,
    // not its own -- via a `data-lumina-target` attribute that overrides
    // the usual "target = this element's own id" rule (see
    // www/index.html's event-reporting logic). That's what lets one
    // EventRouter handler, registered once against the group's id, receive
    // whichever option was picked as `value`, instead of needing one
    // handler per option.
    class RadioGroup {
        public:
            using Option = std::pair<std::string, std::string>; // (value, label)

            RadioGroup(std::string id, std::vector<Option> options, std::string selectedValue = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~RadioGroup();

            const std::string& getSelectedValue() const { return selectedValue; }
            RadioGroup& setSelectedValue(std::string value) { selectedValue = std::move(value); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this group's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation. This is
            // the id every option in the group reports its value against
            // (see the class doc comment above), so one .onChange() here
            // covers however many options exist.
            RadioGroup& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            RadioGroup& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<Option> options;
            std::string selectedValue;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_RADIOGROUP_H
