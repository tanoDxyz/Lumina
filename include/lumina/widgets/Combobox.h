//
// Created by syed tanveer hussain on 11/08/2026.
//

#ifndef PROJECT_COMBOBOX_H
#define PROJECT_COMBOBOX_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // An editable text field paired with a click-to-open dropdown of
    // fixed options -- TextInput plus Menu, not Autocomplete. Autocomplete's
    // dropdown is driven by live keystrokes and shows a filtered subset;
    // Combobox's dropdown shows every option, unfiltered, toggled by the
    // chevron -- the typed value never filters the list. Autocomplete is
    // for search-as-you-type over a large/dynamic set; Combobox is for "N
    // known options, but you may also type something else" (unlike a
    // plain <select>, which forces picking one).
    //
    // Like Menu, the chevron trigger and every option share one target --
    // `id + "-menu"` -- distinguished by whether `value` came along: the
    // trigger reports none (toggle open/closed), an option reports its
    // own text (pick it). One handler on this shared target inspects
    // `value.empty()`, since EventRouter holds only one handler per
    // (target, event) pair.
    //
    // The field's typed value is separate: it reports "change" (blur/
    // Enter, not live keystrokes) against the combobox's own plain `id`,
    // independent of the dropdown.
    class Combobox {
        public:
            Combobox(std::string id, std::vector<std::string> options, std::string value = {}, bool open = false,
                      std::string placeholder = {});

            // See Chart::~Chart() -- same builder-DSL auto-attach mechanism.
            ~Combobox();

            // Replaces the dropdown's option list entirely.
            Combobox& setOptions(std::vector<std::string> options) {
                this->options = std::move(options);
                return *this;
            }

            // Replaces the field's value -- not necessarily one of
            // `options` (see the class comment above).
            Combobox& setValue(std::string value) {
                this->value = std::move(value);
                return *this;
            }

            // Opens or closes the dropdown -- caller-owned state, like
            // Menu's `open`.
            Combobox& setOpen(bool open) {
                this->open = open;
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            // Applied to the text field.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when the field's value is committed (blur/Enter).
            Combobox& onChange(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "change", std::move(handler));
                return *this;
            }

            // Registers `handler` for `eventName` against `id + "-menu"`
            // -- the trigger and options' shared target (see class comment).
            Combobox& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-menu", std::move(eventName),
                                                                     std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Combobox& onMenuClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<std::string> options;
            std::string value;
            bool open;
            std::string placeholder;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_COMBOBOX_H
