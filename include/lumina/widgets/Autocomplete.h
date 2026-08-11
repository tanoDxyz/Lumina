//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_AUTOCOMPLETE_H
#define PROJECT_AUTOCOMPLETE_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A text field with a live-filtered suggestion dropdown. Uses the
    // live `input` event rather than TextInput's `change`, so a handler
    // sees every keystroke, not just the value on blur/Enter -- the
    // deliberate exception to the catalog's "change" default.
    //
    // This widget owns no filtering logic: `suggestions` is whatever list
    // the caller supplies via setSuggestions(), rebuilt by the app's own
    // onInput() handler. The dropdown is only present in the tree while
    // `suggestions` is non-empty -- no separate `open` flag; an empty
    // list means closed.
    //
    // The text field opts into VNode's value-patch-in-place path (see
    // build()'s setOwnValue()), so re-renders while the field is focused
    // (e.g. from the dropdown updating on each keystroke) never
    // destroy/recreate the `<input>`, only the sibling dropdown -- focus
    // and in-progress typing stay intact.
    class Autocomplete {
        public:
            Autocomplete(std::string id, std::string value = {}, std::string placeholder = {});

            // Auto-attaches to the enclosing builder scope, same as
            // Chart::~Chart().
            ~Autocomplete();

            // Replaces the dropdown's contents; an empty list closes it.
            // Not filtered or sorted here -- renders whatever order the
            // caller supplies.
            Autocomplete& setSuggestions(std::vector<std::string> suggestions) {
                this->suggestions = std::move(suggestions);
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            // Applied to the text field.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired on every keystroke with the field's current value --
            // see this class's top comment on "input" vs. "change".
            Autocomplete& onInput(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "input", std::move(handler));
                return *this;
            }

            // Fired when a suggestion is clicked; value is the chosen
            // suggestion's text. Uses a separate target id from the field
            // itself since "input" and "click" mean different things here
            // and need different handlers.
            Autocomplete& onSelect(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-select", "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string value;
            std::string placeholder;
            std::vector<std::string> suggestions;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_AUTOCOMPLETE_H
