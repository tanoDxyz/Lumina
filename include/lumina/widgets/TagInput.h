//
// Created by syed tanveer hussain on 11/08/2026.
//

#ifndef PROJECT_TAGINPUT_H
#define PROJECT_TAGINPUT_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A row of removable tag pills plus a draft text field, built on the
    // same live "input" event Autocomplete uses. Owns no commit logic:
    // `tags` is whatever the caller supplies via setTags(), and turning a
    // draft value into a new tag is the application's onInput() handler's
    // job (see tag_input_example.cpp) -- typically "if the value ends in a
    // comma, trim it, push it as a tag, and clear the draft".
    //
    // Comma-delimited, not Enter-to-commit: Enter in a plain <input> fires
    // no "input" event, so there's no signal to detect it without a new
    // keydown primitive this widget doesn't have.
    //
    // The draft field renders `data-lumina-clear-on=","`: a fast
    // "word, then comma" burst can coalesce into one round trip that goes
    // from an empty draft straight back to an empty draft, which the diff
    // engine sees as no change and never patches. This clears the field
    // client-side immediately instead.
    //
    // Each tag's remove ("x") button reports "click" against
    // `id + "-remove"`, with the tag's text as `value` -- one shared
    // target for every pill, same pattern as RadioGroup/Tabs.
    class TagInput {
        public:
            TagInput(std::string id, std::vector<std::string> tags = {}, std::string draft = {},
                      std::string placeholder = {});

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~TagInput();

            // Replaces the committed tag list entirely.
            TagInput& setTags(std::vector<std::string> tags) {
                this->tags = std::move(tags);
                return *this;
            }

            // Replaces the draft field's current text -- e.g. cleared to
            // "" once a comma commits a new tag.
            TagInput& setDraft(std::string draft) {
                this->draft = std::move(draft);
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the draft text field.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired on every keystroke in the draft field with its full
            // current value. Registered against this widget's own id --
            // the draft field is the only "input"-reporting element here,
            // unlike the remove button which needs its own target.
            TagInput& onInput(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "input", std::move(handler));
                return *this;
            }

            // Fired when any tag's remove button is clicked; value is
            // that tag's text.
            TagInput& onRemoveTag(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-remove", "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<std::string> tags;
            std::string draft;
            std::string placeholder;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TAGINPUT_H
