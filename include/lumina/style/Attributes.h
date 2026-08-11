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
    // the escape hatch for anything Style doesn't model as a typed field:
    // aria-label, data-testid, title, tabindex, etc. Every widget carries
    // one via attributes(), so a one-off attribute never needs a new Style
    // field.
    //
    // Not the mechanism for `id`, `data-lumina-event`, `type`, `style`, or
    // other attributes a widget needs for its own behavior -- those stay
    // hardcoded in each widget's build(). Custom attributes are always
    // appended *after* those, and HTML's "first attribute wins" parsing
    // rule means setting e.g. "id" here silently has no effect rather than
    // corrupting the widget's wiring. Deliberate, see toHtml().
    class Attributes {
        public:
            // Sets `name` to `value`, replacing any existing value.
            // Chainable: `widget.attributes().set("title", "...").set("tabindex", "0");`
            Attributes& set(std::string name, std::string value);

            // Removes `name` if present; no-op otherwise. Chainable.
            Attributes& remove(const std::string& name);

            bool has(const std::string& name) const { return get(name) != nullptr; }
            const std::string* get(const std::string& name) const;

            bool empty() const { return entries.empty(); }

            // Raw name/value pairs, in insertion order -- what
            // VNode::setOwnAttributes() stores so diffTrees can tell if
            // custom attributes changed between renders. Not HTML-escaped;
            // toHtml() below does the escaping.
            const std::vector<std::pair<std::string, std::string>>& getEntries() const { return entries; }

            // Renders every entry as ` name="value"` (escaped, leading
            // space), in insertion order, plus one more attribute --
            // `data-lumina-attr-keys`, listing every name rendered -- so a
            // later SetAttributesOp patch (Diff.h) knows what to clear
            // before applying a new set. Reserved: don't name an attribute
            // "data-lumina-attr-keys" yourself. Empty string if nothing is
            // set, safe to append unconditionally.
            std::string toHtml() const;

        private:
            std::vector<std::pair<std::string, std::string>> entries;
    };
} // style
// lumina

#endif //PROJECT_ATTRIBUTES_H
