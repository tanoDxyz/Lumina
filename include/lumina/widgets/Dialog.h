//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_DIALOG_H
#define PROJECT_DIALOG_H
#include <optional>
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A modal overlay: a full-screen semi-transparent backdrop with a
    // centered panel. Server-driven, same as Tabs/Expansion -- while
    // closed, nothing (not even a hidden placeholder) is rendered into
    // the tree; opening/closing is a real Add/RemoveChildOp on whatever
    // this Dialog's id is a child of, driven by a State<bool> in
    // application code the same way Expansion's body is.
    //
    // Closes via an explicit close button only (reports "click" on this
    // dialog's own id, no value needed) -- deliberately not also via a
    // backdrop click. Backdrop-click-to-close needs stopping the panel's
    // click from bubbling to the backdrop, which under document-level
    // event delegation (see www/index.html) would just as effectively
    // stop the close button's *own* click from ever reaching the
    // delegated listener, since the button is nested inside the panel
    // whose bubbling would be blocked. Solvable with more targeted
    // propagation control, but not worth the complexity for a first cut
    // when one clearly-visible close button already covers the need.
    class Dialog {
        public:
            Dialog(std::string id, std::string title);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Dialog();

            Dialog& setContent(lumina::core::VNode content);

            // The panel's own visual properties (background, border,
            // radius, padding, ...). The backdrop itself isn't
            // styleable -- its look (dim, full-screen) is fixed, the same
            // way Divider's 1px thickness is fixed.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the panel, not the
            // backdrop -- consistent with style() only affecting the panel.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this dialog's own id
            // -- see Button::on()'s doc comment for the full explanation.
            // The close button reports "click" on this same id (see the
            // class doc comment above).
            Dialog& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Dialog& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            // Produces the VNode for this dialog while open. Call
            // conditionally from application code (see main.cpp) -- there
            // is no "closed" VNode to build; a closed dialog simply isn't
            // added to the tree at all.
            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string title;
            std::optional<lumina::core::VNode> content;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_DIALOG_H
