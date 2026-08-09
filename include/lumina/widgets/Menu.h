//
// Created by syed tanveer hussain on 07/08/2026.
//

#ifndef PROJECT_MENU_H
#define PROJECT_MENU_H
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A click-triggered dropdown of actions. Server-driven, same
    // philosophy as Expansion/Dialog: `open` is state the application
    // owns (a State<bool> or similar), and the item list is only ever
    // present in the tree -- not hidden-but-retained via CSS -- while
    // open, exactly like Expansion's body.
    //
    // Both the trigger and every item report a "click" on this Menu's own
    // id (via data-lumina-target), same shared-target-plus-value pattern
    // Tabs/RadioGroup/Chip already use -- but distinguished by whether a
    // value came along: the trigger reports no value (there's only one
    // thing a trigger click can mean: toggle open), an item reports its
    // own itemId as the value. One handler, registered once regardless of
    // how many items exist, covers both:
    //
    //   server.events().on(menu.id(), "click", [&](const std::string& value) {
    //       if (value.empty()) { /* toggle open */ }
    //       else { /* item `value` was chosen -- act on it, then close */ }
    //   });
    class Menu {
        public:
            Menu(std::string id, std::string triggerLabel, bool open = false);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Menu();

            // Registers a menu item, shown only while `open` is true.
            Menu& addItem(std::string itemId, std::string label);

            const std::string& getId() const { return id; }

            // The trigger button's visual properties -- see
            // lumina::style::Style. The dropdown panel and its items use
            // fixed, sensible defaults (not yet exposed through Style),
            // the same scope limit Table's header/cell styling has.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation. Applied to the trigger button.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Registers `handler` for `eventName` on this menu's own id
            // -- see Button::on()'s doc comment for the full explanation.
            // Both the trigger and every item report against this same id
            // (see the class doc comment above), distinguished by whether
            // `value` is empty.
            Menu& on(std::string eventName, lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, std::move(eventName), std::move(handler));
                return *this;
            }

            // Convenience for `.on("click", handler)`.
            Menu& onClick(lumina::core::EventRouter::Handler handler) {
                return on("click", std::move(handler));
            }

            lumina::core::VNode build() const;

        private:
            struct Item {
                std::string itemId;
                std::string label;
            };

            std::string id;
            std::string triggerLabel;
            bool open;
            std::vector<Item> items;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_MENU_H
