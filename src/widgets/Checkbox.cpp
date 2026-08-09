//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Checkbox.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Checkbox::Checkbox(std::string id, std::string label, bool checked)
        : id(std::move(id)), label(std::move(label)), checked(checked) {}

    Checkbox::~Checkbox() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode Checkbox::build() const {
        // The <label> is the root element and carries `id` -- matching
        // every other widget's contract that the VNode's id addresses the
        // single root tag its whole markup replaces on a SetOutputOp
        // patch. data-lumina-event also lives here, not on the inner
        // <input>: a "change" event on the input bubbles up to the label
        // (standard DOM behavior for form controls), so the client's
        // single listener still catches it -- see www/index.html's
        // event.target vs `el` handling, which reads the *value* from
        // whichever element actually changed but reports the *id* of
        // whichever element the listener is attached to.
        std::string html = "<label id=\"" + id + "\" class=\"lumina-checkbox\" data-lumina-event=\"change\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + "><input type=\"checkbox\"";
        if (checked) {
            html += " checked";
        }
        html += "> " + lumina::core::escapeHtml(label) + "</label>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
