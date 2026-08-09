//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_DIFF_H
#define PROJECT_DIFF_H
#include "lumina/core/VNode.h"

#include <nlohmann/json.hpp>

#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace lumina::core {
    // Replaces the element identified by `targetId`'s entire rendered
    // output (its outerHTML) with `html`. Emitted for a leaf node -- or
    // any node the differ didn't need to recurse further into -- whose
    // content changed since the last render.
    struct SetOutputOp {
        std::string targetId;
        std::string html;
    };

    // A new child, identified by `targetId`, appeared under `parentId`
    // that wasn't there in the previous render. `html` is its full
    // rendered output. Always an append -- see diffTrees()'s doc comment
    // for why this doesn't carry positional information.
    struct AddChildOp {
        std::string parentId;
        std::string targetId;
        std::string html;
    };

    // A child, identified by `targetId`, that used to exist under
    // `parentId` is gone in the new render.
    struct RemoveChildOp {
        std::string parentId;
        std::string targetId;
    };

    // The element identified by `targetId`'s own `style` attribute should
    // be replaced with `style`, in place -- no other attribute touched,
    // and critically, no children touched or replaced. This is what makes
    // a container's own wrapper style (see VNode::getOwnStyle) patchable
    // without the SetOutputOp alternative's real cost: replacing the whole
    // subtree via outerHTML would destroy every descendant DOM node,
    // losing focus state, scroll position, and (before the event-
    // delegation fix in www/index.html) event listeners.
    struct SetStyleOp {
        std::string targetId;
        std::string style;
    };

    // The form control identified by `targetId`'s own `.value` should
    // become `value` -- applied via a JS property assignment
    // (`el.value = ...`), not an attribute or outerHTML replacement. This
    // is what makes TextInput/TextArea/NumberInput/Slider's live edits
    // survive a re-render triggered by something else on the page (see
    // VNode::getOwnValue): the DOM node is never destroyed, so focus,
    // cursor position, and text selection are all untouched by a value
    // update that doesn't originate from this exact field.
    struct SetValueOp {
        std::string targetId;
        std::string value;
    };

    // The element identified by `targetId`'s custom HTML attributes (see
    // lumina::style::Attributes, VNode::getOwnAttributes()) should become
    // exactly `attributes` -- the full current set, not a diff against
    // whatever was there before, the same "always the full new value"
    // shape SetStyleOp already has. Applying this client-side does need
    // more care than SetStyleOp though: unlike `style`, which is one
    // attribute always safe to blindly overwrite, an arbitrary attribute
    // set can gain or lose *names* between renders, and the client has no
    // other record of which attribute names this mechanism previously
    // added -- see Attributes::toHtml()'s `data-lumina-attr-keys` marker
    // and www/index.html's "setAttributes" case for how that gap is
    // closed without ever touching an attribute (id, style, data-lumina-
    // event, ...) this mechanism doesn't own.
    struct SetAttributesOp {
        std::string targetId;
        std::vector<std::pair<std::string, std::string>> attributes;
    };

    // One diff result. A render typically produces a handful of these,
    // batched into a single WebSocket message by Server::broadcastPatches.
    using PatchOp =
        std::variant<SetOutputOp, AddChildOp, RemoveChildOp, SetStyleOp, SetValueOp, SetAttributesOp>;

    // Serializes one PatchOp to the wire format Server::broadcastPatches
    // sends and www/index.html's applyPatch() parses:
    //   SetOutputOp     -> {"op":"setOutput","target":id,"html":...}
    //   AddChildOp      -> {"op":"addChild","parent":id,"target":id,"html":...}
    //   RemoveChildOp   -> {"op":"removeChild","parent":id,"target":id}
    //   SetStyleOp      -> {"op":"setStyle","target":id,"style":...}
    //   SetValueOp      -> {"op":"setValue","target":id,"value":...}
    //   SetAttributesOp -> {"op":"setAttributes","target":id,"attributes":{name:value, ...}}
    nlohmann::json toJson(const PatchOp& patch);

    // Computes the ops needed to turn `oldTree` into `newTree`, addressed
    // by VNode id rather than tree position -- a "keyed" diff, the same
    // idea React/Flutter use keys for: a node is "the same node across
    // renders" if it has the same id, regardless of where in its parent's
    // child list it sits.
    //
    // @par How it decides where to stop and patch
    // Two matched nodes (same id, present in both trees) whose
    // getOutput() strings are byte-identical are skipped entirely,
    // children included -- rendered output already encodes the whole
    // subtree, so identical output guarantees an identical subtree. When
    // output differs: a node with no children is a leaf, so it's replaced
    // wholesale via SetOutputOp; a node with children is recursed into
    // instead, via the same id-matching, to find the smaller set of
    // descendant changes rather than replacing the whole container.
    //
    // @warning This entire strategy depends on a precondition VNode itself
    // does not enforce: every container's `output` must actually include
    // its children's `output` (exactly what Row/Column::build() do --
    // concatenate each child's rendered output into the wrapper). If a
    // node's `output` doesn't reflect its children -- e.g. built by hand
    // with a placeholder string, as an early version of this diff engine's
    // own test suite did by mistake -- the short-circuit above will treat
    // an actually-changed subtree as identical and silently produce zero
    // patches for it.
    //
    // @par A container's own wrapper style and attributes
    // Separately from the output-equality short-circuit above, a matched
    // container (has children) also has its VNode::getOwnStyle() and
    // VNode::getOwnAttributes() each compared independently; either
    // differing emits a SetStyleOp / SetAttributesOp for it *in addition
    // to* recursing into children -- all three (style, attributes,
    // children) are independent axes (a container's own background
    // changing is unrelated to whether a custom attribute or any specific
    // child's content changed) and are patched independently, each
    // without disturbing the others. This is specifically what makes
    // Theme-driven container styling (see main.cpp's app-root background)
    // patchable without replacing -- and thereby losing all state and
    // listeners on -- the entire subtree.
    //
    // @par Value-bearing form controls never get replaced
    // A matched node whose VNode::getOwnValue() is set (TextInput,
    // TextArea, NumberInput, Slider) is handled before the leaf/container
    // branch above ever runs: its style, attributes, and value are each
    // compared and patched independently (SetStyleOp/SetAttributesOp/
    // SetValueOp), and no SetOutputOp is ever emitted for it, regardless
    // of what else about its output changed. See VNode::getOwnValue()'s
    // doc comment for the precondition this relies on (nothing except
    // style/attributes/value legitimately changes on such a node after
    // construction) and why it exists (outerHTML replacement would
    // silently steal keyboard focus and in-progress edits).
    //
    // @par Added children have no position
    // AddChildOp always means "append to parentId" -- there's currently no
    // way to express "insert before sibling X". Fine for the current demo
    // (children are only ever appended in practice), but worth knowing
    // before leaning on this for a widget that reorders/inserts children
    // in the middle of a list.
    std::vector<PatchOp> diffTrees(const VNode& oldTree, const VNode& newTree);
} // core
// lumina

#endif //PROJECT_DIFF_H
