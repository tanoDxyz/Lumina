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
    // centered panel. Server-driven, like Tabs/Expansion -- while closed,
    // nothing is rendered into the tree; opening/closing is a real Add/
    // RemoveChildOp driven by a State<bool> in application code.
    //
    // Closes via an explicit close button only (reports "click" on this
    // dialog's own id), not a backdrop click -- stopping the panel's
    // click from bubbling to the backdrop would, under document-level
    // event delegation, also block the close button's own click from
    // reaching the listener. Not worth the added propagation-control
    // complexity when one visible close button already covers the need.
    class Dialog {
        public:
            Dialog(std::string id, std::string title);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Dialog();

            Dialog& setContent(lumina::core::VNode content);

            // The panel's own visual properties (background, border,
            // radius, padding, ...). The backdrop isn't styleable -- its
            // look (dim, full-screen) is fixed.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            // Applied to the panel, not the backdrop, same as style().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this dialog's own id
            // -- see Button::on(). The close button reports "click" on
            // this same id (see class comment above).
            Dialog& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Dialog& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            // Produces the VNode for this dialog while open. Call
            // conditionally from application code -- there's no "closed"
            // VNode; a closed dialog simply isn't added to the tree.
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
