//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_VNODE_H
#define PROJECT_VNODE_H
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lumina::core {
    // Escapes the five HTML-significant characters (& < > " ') in `text`
    // so it's safe to interpolate into an HTML attribute or text node.
    // Every widget embedding caller-supplied text should route it
    // through this first -- output here is plain string concatenation,
    // not an auto-escaping template engine, so skipping this on
    // user-controlled text is an XSS opening.
    std::string escapeHtml(std::string_view text);

    // A single node in the server-side render tree. Carries a stable id
    // (doubles as the HTML element's id, and is what the diff/patch
    // engine addresses), its already-rendered HTML (`output`, typically
    // including children's markup), and its child nodes.
    //
    // Widgets (Button, Picker, ...) and layouts (Row, Column, ...) each
    // build one of these from their own state via their own `build()`.
    // VNode itself is a plain, widget-agnostic data holder.
    class VNode {
        public:
            VNode() = default;

            // id: stable identifier. output: fully rendered HTML
            // (defaults to empty, filled in later via setOutput()).
            explicit VNode(std::string id, std::string output = {});

            const std::string& getId() const { return id; }
            const std::string& getOutput() const { return output; }
            const std::vector<VNode>& getChildren() const { return children; }

            void setOutput(std::string newOutput);

            // Records `child` as one of this node's children. Doesn't
            // touch `output` -- callers (see Row/Column::build) fold
            // each child's output into their own HTML themselves;
            // addChild only maintains tree structure for traversal.
            void addChild(VNode child);

            // A widget's own `style="..."` string, tracked *separately*
            // from `output` so diffTrees can tell "this node's own style
            // changed" apart from "a child changed" -- output alone
            // conflates the two once a node has children. Without this,
            // a container whose style depends on runtime state (a Theme
            // switch) would never get patched, since diffNode only
            // recurses into children otherwise. Set by Row/Column/
            // Card/Table, and by TextInput/TextArea/NumberInput/Slider
            // alongside getOwnValue() below.
            const std::string& getOwnStyle() const { return ownStyle; }
            void setOwnStyle(std::string style);

            // A form-control leaf's own current value (TextInput's text,
            // Slider's number, ...), tracked separately from `output`.
            // Without this, any re-render that changes `output` for any
            // reason would replace the whole element via outerHTML,
            // destroying the DOM node and stealing focus/in-progress
            // edits. When set (has_value()), diffNode patches style/value
            // independently instead of replacing the node -- see
            // Diff.cpp. Unset (default) for non-form-control widgets.
            //
            // @warning Widgets that opt into this are trusted to have
            // nothing else about their markup change after construction
            // (id, placeholder, min/max/step, ...) -- only style and
            // value are independently patchable. Don't set this on a
            // widget whose other attributes can legitimately change
            // between renders.
            const std::optional<std::string>& getOwnValue() const { return ownValue; }
            void setOwnValue(std::string value);

            // A widget's custom (non-style, non-value) HTML attributes --
            // see lumina::style::Attributes::getEntries() -- tracked
            // separately from `output` for the same reason as ownStyle:
            // without it, a container or value-bearing leaf like
            // TextInput would have no way for diffTrees to notice a
            // custom attribute changed, since neither branch falls
            // through to a generic output comparison. Widgets that
            // expose .attributes() and are containers or value-bearing
            // leaves should call this; plain leaves don't need to (their
            // output-equality check catches attribute changes for free).
            const std::vector<std::pair<std::string, std::string>>& getOwnAttributes() const {
                return ownAttributes;
            }
            void setOwnAttributes(std::vector<std::pair<std::string, std::string>> attributes);

        private:
            std::string id;
            std::vector<VNode> children;
            std::string output;
            std::string ownStyle;
            std::optional<std::string> ownValue;
            std::vector<std::pair<std::string, std::string>> ownAttributes;
    };
} // core
// lumina

#endif //PROJECT_VNODE_H
