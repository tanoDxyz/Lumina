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
    // Escapes the five HTML-significant characters (& < > " ') in `text` so
    // it's safe to interpolate into an HTML attribute or text node. Every
    // widget that embeds caller-supplied text (a button's label, a picker's
    // option text, ...) into its rendered output is expected to route it
    // through this first -- rendered HTML here comes from plain std::string
    // concatenation, not a templating engine that escapes by default, so
    // skipping this on user-controlled text is an XSS opening.
    std::string escapeHtml(std::string_view text);

    // A single node in the server-side render tree. Each node carries a
    // stable id (doubles as the HTML element's id attribute, and is the
    // target a future diff/patch engine addresses), the already-rendered
    // HTML for itself (`output`, typically including its children's
    // markup), and its child nodes for traversal.
    //
    // Widgets (Button, Picker, ...) and layouts (Row, Column, ...) each know
    // how to build one of these from their own current state via their own
    // `build()` method -- VNode itself is a plain, widget-agnostic data
    // holder, not a widget.
    class VNode {
        public:
            VNode() = default;

            // id: stable identifier for this node. output: the fully
            // rendered HTML for this node (defaults to empty for a node
            // whose output will be filled in after construction via
            // setOutput()).
            explicit VNode(std::string id, std::string output = {});

            const std::string& getId() const { return id; }
            const std::string& getOutput() const { return output; }
            const std::vector<VNode>& getChildren() const { return children; }

            void setOutput(std::string newOutput);

            // Records `child` as one of this node's children. Does not
            // touch `output` -- callers that build their own HTML string
            // (see Row/Column::build) are expected to fold each child's
            // output into it themselves; addChild only maintains the tree
            // structure for traversal.
            void addChild(VNode child);

            // A widget's own `style="..."` string, tracked *separately*
            // from `output`. This exists purely so lumina::core::diffTrees
            // can tell "this node's own style changed" apart from "one of
            // its children changed" -- two facts `output` alone conflates
            // once a node has children, since output already includes
            // every child's rendered content. Without this, a container
            // whose own style depends on something that changes at
            // runtime (a Theme switch, say) would never get patched at
            // all: diffNode only ever recurses into a container's
            // children, it never emits a patch for the container itself.
            // Set by Row/Column/Card/Table for their own wrapper CSS, and
            // by TextInput/TextArea/NumberInput/Slider alongside
            // getOwnValue() below.
            const std::string& getOwnStyle() const { return ownStyle; }
            void setOwnStyle(std::string style);

            // A form-control leaf's own current value (TextInput's text,
            // Slider's number, ...), tracked separately from `output` for
            // the same reason as ownStyle, but solving a different
            // problem: without it, any re-render that changes this
            // widget's `output` for *any* reason (even an unrelated style
            // change from a Theme switch) replaces the whole element via
            // outerHTML, which destroys and recreates the DOM node --
            // silently stealing keyboard focus and any uncommitted
            // in-progress edit out from under whoever's typing in it. When
            // set (has_value()), diffNode patches style/value independently
            // via setAttribute/`.value =` instead of ever replacing this
            // node outright -- see Diff.cpp. Unset (the default) for every
            // widget that isn't a form control; those keep the original
            // outerHTML-replacement behavior unchanged.
            //
            // @warning Widgets that opt into this are trusted to have
            // nothing else about their own markup change after
            // construction (id, placeholder, min/max/step, ...) -- only
            // style and value are tracked as independently patchable axes.
            // Don't set this on a widget whose non-style, non-value
            // attributes can legitimately change between renders.
            const std::optional<std::string>& getOwnValue() const { return ownValue; }
            void setOwnValue(std::string value);

            // A widget's custom (non-style, non-value) HTML attributes --
            // see lumina::style::Attributes::getEntries() -- tracked
            // separately from `output` for exactly the reason ownStyle is:
            // without it, a container (whose diffNode branch only ever
            // recurses into children plus checks ownStyle) or a value-
            // bearing leaf like TextInput (whose branch returns
            // unconditionally after checking style/value, never falling
            // through to a generic output comparison at all) would have
            // no way for lumina::core::diffTrees to ever notice a custom
            // attribute changed on its own -- the change would be present
            // in `output` but silently never patched. Every widget that
            // exposes .attributes() and is either a container or a
            // value-bearing leaf is expected to call this; plain leaves
            // don't need to (see setOutput()'s doc comment -- their
            // output-equality check already catches an attribute change
            // for free via a full SetOutputOp).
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
