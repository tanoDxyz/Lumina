//
// Created by syed tanveer hussain on 11/08/2026.
//

#include "lumina/widgets/TagInput.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    TagInput::TagInput(std::string id, std::vector<std::string> tags, std::string draft, std::string placeholder)
        : id(std::move(id)), tags(std::move(tags)), draft(std::move(draft)), placeholder(std::move(placeholder)) {}

    TagInput::~TagInput() {
        lumina::core::registerWithCurrentParent(build());
    }

    lumina::core::VNode TagInput::build() const {
        // Tag pills: one leaf covering the whole strip (same choice
        // Autocomplete's suggestion dropdown makes) -- a leaf's changed
        // output is picked up automatically, no per-tag keying needed for
        // a list this small.
        const std::string tagsId = id + "-tags";
        std::string tagsHtml;
        for (const auto& tag : tags) {
            tagsHtml += "<span class=\"lumina-chip\" style=\"display:inline-flex;align-items:center;gap:6px;"
                        "border-radius:999px;padding:2px 4px 2px 10px;font-size:0.85rem;line-height:1.6;\">" +
                        lumina::core::escapeHtml(tag) +
                        "<button type=\"button\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                        "-remove\" value=\"" + lumina::core::escapeHtml(tag) +
                        "\" style=\"cursor:pointer;border:none;background:none;font:inherit;color:inherit;"
                        "line-height:1;padding:0 2px;font-size:1rem;\">&times;</button></span>";
        }
        lumina::core::VNode tagsNode(tagsId, "<span id=\"" + tagsId + "\" style=\"display:contents;\">" + tagsHtml +
                                                  "</span>");

        // Draft field: same value-patch-in-place opt-in as Autocomplete's
        // input, so it's never destroyed/recreated mid-edit while
        // keystrokes re-render the tag strip beside it.
        //
        // data-lumina-clear-on="," handles a real edge case: a fast
        // "word, then comma" burst can throttle into one round trip that
        // goes from an empty draft straight to an empty draft (comma
        // commits and clears in the same update), which the diff engine
        // sees as no change and never patches -- leaving stale text in
        // the field. This clears it client-side the instant a comma is
        // typed.
        const std::string inputId = id + "-input";
        std::string inputHtml =
            "<input type=\"text\" id=\"" + inputId + "\" class=\"lumina-input lumina-taginput-input\" "
            "data-lumina-event=\"input\" data-lumina-target=\"" + id + "\" data-lumina-clear-on=\",\" value=\"" +
            lumina::core::escapeHtml(draft) + "\"";
        if (!placeholder.empty()) {
            inputHtml += " placeholder=\"" + lumina::core::escapeHtml(placeholder) + "\"";
        }
        inputHtml += " style=\"flex:1;min-width:80px;border:none;outline:none;background:none;font:inherit;"
                     "color:inherit;padding:4px;\"";
        inputHtml += customAttributes.toHtml() + ">";
        lumina::core::VNode inputNode(inputId, std::move(inputHtml));
        inputNode.setOwnAttributes(customAttributes.getEntries());
        inputNode.setOwnValue(draft);

        // Outer box: a container (two children below), so it needs
        // setOwnStyle() to stay patchable across renders.
        const std::string css =
            "display:flex;flex-wrap:wrap;align-items:center;gap:6px;border:1px solid var(--lumina-border);"
            "border-radius:6px;padding:4px 8px;" +
            lumina::style::toCss(visualStyle);
        std::string html = "<div id=\"" + id + "\" class=\"lumina-taginput\" style=\"" +
                            lumina::core::escapeHtml(css) + "\">" + tagsNode.getOutput() + inputNode.getOutput() +
                            "</div>";

        lumina::core::VNode node(id, std::move(html));
        node.setOwnStyle(css);
        node.addChild(std::move(tagsNode));
        node.addChild(std::move(inputNode));
        return node;
    }
} // widgets
// lumina
