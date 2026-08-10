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
    // A text field with a live-filtered suggestion dropdown -- the first
    // (and, at time of writing, only) widget built on the live `input`
    // event primitive (see www/index.html's own doc comment on
    // handleInputEvent) rather than TextInput's own "change", so a
    // handler sees every keystroke, not just the value on blur/Enter.
    // See TextInput.h's own doc comment for why "change" stays the
    // catalog's default and this is the deliberate exception, not the
    // other way around.
    //
    // Like Tree/Timeline, this widget owns no filtering logic of its own
    // -- `suggestions` is whatever list the caller currently supplies
    // (see setSuggestions()), rebuilt fresh against live input in the
    // application's own onInput() handler (see autocomplete_example.cpp).
    // The dropdown itself is only ever present in the tree -- an
    // AddChildOp/RemoveChildOp, not a CSS-hidden node, the same
    // "not hidden-but-retained" choice Menu's own item list makes --
    // while `suggestions` is non-empty. There's no separate `open` flag
    // to manage: an empty suggestion list already means "closed", so the
    // caller closes the dropdown the same way it opens one, by changing
    // what it passes to setSuggestions().
    //
    // The text field itself opts into VNode's value-patch-in-place path
    // (see build()'s own setOwnValue() call, same as TextInput) --
    // whatever else on the page re-renders while this field is focused
    // and mid-edit (most obviously: every keystroke here changing the
    // dropdown's own contents) never destroys/recreates the `<input>`
    // itself, only the sibling dropdown beside it, so focus and
    // in-progress typing are never disturbed by this widget's own live
    // updates.
    class Autocomplete {
        public:
            Autocomplete(std::string id, std::string value = {}, std::string placeholder = {});

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Autocomplete();

            // Replaces the dropdown's contents entirely -- an empty list
            // closes it (see this class's own top comment). Not
            // necessarily filtered or sorted by this class in any way;
            // whatever order the caller supplies is what renders.
            Autocomplete& setSuggestions(std::vector<std::string> suggestions) {
                this->suggestions = std::move(suggestions);
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the text field.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired on every keystroke (not just blur/Enter) with the
            // field's current full value -- see this class's own top
            // comment on the "input" vs. "change" distinction.
            Autocomplete& onInput(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "input", std::move(handler));
                return *this;
            }

            // Fired when a suggestion is clicked; value is the chosen
            // suggestion's own text. A distinct target id from the field
            // itself, the same "one shared target per kind of
            // interaction" pattern Tree's own toggle/select/check split
            // uses (see Tree.h's own top comment) -- this field's own
            // "input" reports and a suggestion's own "click" report mean
            // different things and need different handlers.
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
