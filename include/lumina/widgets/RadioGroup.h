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
    // Every radio input reports the SAME target -- this group's own id --
    // via `data-lumina-target`, overriding the usual "target = own id"
    // rule. That's what lets one EventRouter handler, registered once,
    // receive whichever option was picked as `value`.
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
            // -- see Button::on() for the full explanation. This is the
            // id every option reports its value against, so one
            // .onChange() here covers however many options exist.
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
