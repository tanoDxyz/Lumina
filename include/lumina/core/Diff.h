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
    // output (its outerHTML) with `html`. Emitted for a leaf node, or
    // any node the differ didn't recurse into, whose content changed.
    struct SetOutputOp {
        std::string targetId;
        std::string html;
    };

    // A new child, identified by `targetId`, appeared under `parentId`.
    // `html` is its full rendered output. Always an append -- see
    // diffTrees() for why there's no positional info.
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

    // Replaces the `style` attribute of the element identified by
    // `targetId`, in place -- no other attribute or children touched.
    // Lets a container's own wrapper style (see VNode::getOwnStyle) be
    // patched without an outerHTML replacement, which would destroy
    // every descendant DOM node and its focus/scroll state.
    struct SetStyleOp {
        std::string targetId;
        std::string style;
    };

    // Sets the form control identified by `targetId`'s `.value` via a JS
    // property assignment (`el.value = ...`), not outerHTML replacement.
    // Lets TextInput/TextArea/NumberInput/Slider survive a re-render
    // triggered by something else: the DOM node isn't destroyed, so
    // focus, cursor position, and selection stay intact.
    struct SetValueOp {
        std::string targetId;
        std::string value;
    };

    // Sets the custom HTML attributes (see lumina::style::Attributes,
    // VNode::getOwnAttributes()) of the element identified by `targetId`
    // to exactly `attributes` -- the full current set, not a diff. Unlike
    // `style`, an attribute set can gain or lose names between renders;
    // the client tracks which names it previously added via
    // Attributes::toHtml()'s `data-lumina-attr-keys` marker so it can
    // remove stale ones without touching attributes this mechanism
    // doesn't own (id, style, data-lumina-event, ...).
    struct SetAttributesOp {
        std::string targetId;
        std::vector<std::pair<std::string, std::string>> attributes;
    };

    // One diff result. A render typically produces a handful of these,
    // batched into a single WebSocket message by Server::broadcastPatches.
    using PatchOp =
        std::variant<SetOutputOp, AddChildOp, RemoveChildOp, SetStyleOp, SetValueOp, SetAttributesOp>;

    // Serializes one PatchOp to the wire format the client parses:
    //   SetOutputOp     -> {"op":"setOutput","target":id,"html":...}
    //   AddChildOp      -> {"op":"addChild","parent":id,"target":id,"html":...}
    //   RemoveChildOp   -> {"op":"removeChild","parent":id,"target":id}
    //   SetStyleOp      -> {"op":"setStyle","target":id,"style":...}
    //   SetValueOp      -> {"op":"setValue","target":id,"value":...}
    //   SetAttributesOp -> {"op":"setAttributes","target":id,"attributes":{name:value, ...}}
    nlohmann::json toJson(const PatchOp& patch);

    // Computes the ops needed to turn `oldTree` into `newTree`, addressed
    // by VNode id rather than tree position -- a "keyed" diff: a node is
    // "the same" across renders if it has the same id, regardless of
    // position in its parent's child list.
    //
    // @par Where it stops and patches
    // Two matched nodes (same id, present in both trees) with
    // byte-identical getOutput() are skipped entirely, children included
    // -- rendered output already encodes the whole subtree. When output
    // differs: a leaf (no children) is replaced wholesale via
    // SetOutputOp; a node with children is recursed into instead, to
    // find the smaller set of descendant changes.
    //
    // @warning Relies on a precondition VNode doesn't enforce: every
    // container's `output` must actually include its children's output
    // (Row/Column::build() does this by concatenation). If it doesn't,
    // the short-circuit above will treat a changed subtree as identical
    // and silently produce zero patches for it.
    //
    // @par Container style and attributes
    // A matched container also has VNode::getOwnStyle() and
    // getOwnAttributes() compared independently; either differing emits
    // a SetStyleOp / SetAttributesOp *in addition to* recursing into
    // children. Style, attributes, and children are independent axes,
    // patched independently -- this is what makes Theme-driven container
    // styling patchable without replacing (and losing state/listeners
    // on) the whole subtree.
    //
    // @par Value-bearing form controls are never replaced
    // A matched node with VNode::getOwnValue() set (TextInput, TextArea,
    // NumberInput, Slider) is handled before the leaf/container branch:
    // style, attributes, and value are compared and patched
    // independently, and no SetOutputOp is ever emitted for it. See
    // VNode::getOwnValue() for the precondition this relies on.
    //
    // @par Added children have no position
    // AddChildOp always means "append to parentId" -- there's no way to
    // express "insert before sibling X" yet. Fine while children are
    // only ever appended; worth knowing before relying on this for
    // reordering/mid-list insertion.
    std::vector<PatchOp> diffTrees(const VNode& oldTree, const VNode& newTree);
} // core
// lumina

#endif //PROJECT_DIFF_H
