//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_ATTRIBUTES_H
#define PROJECT_ATTRIBUTES_H
#include <string>
#include <utility>
#include <vector>

namespace lumina::style {
    // A small, ordered bag of arbitrary HTML attribute name/value pairs --
    // the escape hatch for anything Style doesn't (and shouldn't) model as
    // a typed field: aria-label, data-testid, title, tabindex,
    // autocomplete, spellcheck, or any future HTML attribute this
    // framework hasn't caught up to yet. Every widget carries one (see its
    // attributes() accessor) so adding a one-off attribute never needs a
    // new Style field or a widget-specific special case.
    //
    // Deliberately NOT the mechanism for `id`, `data-lumina-event`,
    // `type`, `style`, or any other attribute a widget needs for its own
    // correct behavior -- those stay hardcoded in each widget's build().
    // Custom attributes are always appended *after* everything a widget
    // emits itself, and HTML's own "the first attribute of a given name
    // wins, later duplicates of the same name are ignored" parsing rule
    // means a caller who sets e.g. "id" or "data-lumina-event" here
    // silently has no effect, rather than corrupting the widget's own
    // wiring. That's a deliberate safety property of the ordering, not an
    // oversight -- see toHtml().
    class Attributes {
        public:
            // Sets `name` to `value`, replacing any existing value already
            // set for the same name. Chainable, so multiple attributes can
            // be set in one expression:
            // `widget.attributes().set("title", "...").set("tabindex", "0");`
            Attributes& set(std::string name, std::string value);

            // Removes `name` if present; a no-op otherwise. Chainable.
            Attributes& remove(const std::string& name);

            bool has(const std::string& name) const { return get(name) != nullptr; }
            const std::string* get(const std::string& name) const;

            bool empty() const { return entries.empty(); }

            // The raw name/value pairs, in insertion order -- what
            // VNode::setOwnAttributes() stores so lumina::core::diffTrees
            // can tell whether a node's custom attributes actually changed
            // between renders (see VNode::getOwnAttributes()'s doc
            // comment). Not HTML-escaped -- these are meant for direct
            // comparison/JSON serialization, not embedding in markup;
            // toHtml() below is the one that escapes.
            const std::vector<std::pair<std::string, std::string>>& getEntries() const { return entries; }

            // Renders every entry as ` name="value"` (each with a leading
            // space, values HTML-escaped), in insertion order, ready to
            // concatenate directly onto the end of an opening tag's other
            // attributes, followed by one more attribute of this class's
            // own -- `data-lumina-attr-keys`, listing every name just
            // rendered -- so that a later SetAttributesOp patch (see
            // Diff.h) knows which attributes to clear before applying a
            // new set, without needing to touch anything this class
            // doesn't own (id, style, data-lumina-event, ...). Reserved:
            // don't set an attribute literally named "data-lumina-attr-
            // keys" here, it'll collide with this bookkeeping. Empty
            // string if nothing is set -- safe to always append this to a
            // widget's build() output unconditionally.
            std::string toHtml() const;

        private:
            std::vector<std::pair<std::string, std::string>> entries;
    };
} // style
// lumina

#endif //PROJECT_ATTRIBUTES_H
