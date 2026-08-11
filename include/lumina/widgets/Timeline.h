//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_TIMELINE_H
#define PROJECT_TIMELINE_H
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A vertical feed of dated/titled entries -- a connector line down
    // the left edge with a colored dot per entry, title/timestamp/
    // description to the right. Purely a display widget, reports no
    // events. Each entry is a real child VNode, not one blob, so
    // appending an entry to a growing feed costs one AddChildOp, not a
    // full re-send.
    class Timeline {
        public:
            struct Entry {
                std::string id;
                std::string title;
                // Caller-formatted display string ("2 min ago", "Aug 10,
                // 2026 14:03") -- not parsed or validated.
                std::string timestamp;
                // Optional -- omitted from rendering entirely when empty,
                // not rendered as an empty paragraph.
                std::string description;
                // Unset picks a color from the same built-in palette
                // Chart/LiveChart use, by entry index.
                std::optional<lumina::style::Color> color;

                // Defaulted so a caller can put std::vector<Entry> in a
                // State<T> and get set()'s skip-if-unchanged optimization
                // (see State.h).
                bool operator==(const Entry&) const = default;
            };

            explicit Timeline(std::string id);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Timeline();

            // Appends one entry to the bottom of the feed.
            Timeline& addEntry(Entry entry);

            std::size_t size() const { return entries.size(); }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Each entry is a real child VNode, keyed by its own id, so
            // an appended entry diffs as one AddChildOp, not a
            // whole-widget replace.
            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<Entry> entries;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TIMELINE_H
