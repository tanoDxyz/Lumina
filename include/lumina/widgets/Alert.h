//
// Created by syed tanveer hussain on 11/08/2026.
//

#ifndef PROJECT_ALERT_H
#define PROJECT_ALERT_H
#include <string>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A persistent, inline contextual message with a severity level --
    // not NotificationCenter's stacked, auto-dismissing toast queue.
    // Alert sits wherever the caller places it in the tree, stays until
    // the caller removes it (no timer), and is one message, not a queue.
    // Use it for "3 errors found in this form"; use NotificationCenter
    // for transient, fire-and-forget messages like "connection restored".
    //
    // Shares NotificationCenter's four-level palette (Info/Success/Warn/
    // Error) for visual consistency.
    class Alert {
        public:
            enum class Level { Info, Success, Warn, Error };

            Alert(std::string id, std::string text, Level level = Level::Info, bool dismissible = false);

            // Auto-attaches to the enclosing builder scope, same as
            // Chart::~Chart().
            ~Alert();

            Alert& setText(std::string text) {
                this->text = std::move(text);
                return *this;
            }
            Alert& setLevel(Level level) {
                this->level = level;
                return *this;
            }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when the dismiss ("x") button is clicked -- only
            // rendered if `dismissible` was set at construction. Like
            // Dialog's close button, this widget doesn't remove itself;
            // the handler must stop including this Alert in the next
            // render (typically a State<bool> flip).
            Alert& onDismiss(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-dismiss", "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::string text;
            Level level;
            bool dismissible;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_ALERT_H
