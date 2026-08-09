//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_PICKER_H
#define PROJECT_PICKER_H
#include <string>
#include <utility>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A dropdown/select widget: one value chosen out of a fixed list of
    // options. Renders to a <select> with one <option> per entry; the
    // option matching the current selection gets the `selected` attribute.
    //
    // Like Button, carries a data-lumina-event attribute ("change" here)
    // so the client -> server event-reporting flow can route selection
    // changes back to a server-side handler (see Server::onMessage/
    // EventRouter).
    class Picker {
        public:
            // Each option is a (value, label) pair: `value` is what gets
            // reported back to the server when this option is chosen,
            // `label` is the text the user sees in the dropdown.
            using Option = std::pair<std::string, std::string>;

            Picker(std::string id, std::vector<Option> options, std::string selectedValue = {});

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Picker();

            const std::string& getId() const { return id; }
            const std::string& getSelectedValue() const { return selectedValue; }
            const std::vector<Option>& getOptions() const { return options; }

            // Changes the current selection. Does not validate that `value`
            // matches one of the configured options -- an unmatched value
            // simply renders with no option marked `selected`. Returns
            // *this so it chains with this class's other setters.
            Picker& setSelectedValue(std::string value);

            // Replaces the full option list. Returns *this.
            Picker& setOptions(std::vector<Option> newOptions);

            // This picker's visual properties -- see lumina::style::Style.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this picker's own id
            // with whatever Server is currently running -- see
            // Button::on()'s doc comment for the full explanation.
            Picker& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("change", handler)`.
            Picker& onChange(lumina::core::EventRouter::Handler handler) {
                return on("change", std::move(handler));
            }

            // Produces the VNode for this picker's current state.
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

#endif //PROJECT_PICKER_H
