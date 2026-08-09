//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/core/Diff.h"

#include <type_traits>
#include <unordered_map>
#include <unordered_set>

namespace lumina::core {
    namespace {
        void diffNode(const VNode& oldNode, const VNode& newNode, std::vector<PatchOp>& patches);

        // Matches children by id rather than position, so a child list
        // that gained, lost, or reordered entries produces Add/Remove ops
        // for exactly the ones that actually changed instead of treating
        // the whole list as replaced. Recurses into every id present in
        // both lists via diffNode.
        void diffChildren(const VNode& oldParent, const VNode& newParent, std::vector<PatchOp>& patches) {
            std::unordered_map<std::string, const VNode*> oldById;
            oldById.reserve(oldParent.getChildren().size());
            for (const auto& child : oldParent.getChildren()) {
                oldById.emplace(child.getId(), &child);
            }

            std::unordered_set<std::string> newIds;
            newIds.reserve(newParent.getChildren().size());
            for (const auto& newChild : newParent.getChildren()) {
                newIds.insert(newChild.getId());
                const auto it = oldById.find(newChild.getId());
                if (it == oldById.end()) {
                    patches.push_back(AddChildOp{newParent.getId(), newChild.getId(), newChild.getOutput()});
                } else {
                    diffNode(*it->second, newChild, patches);
                }
            }

            for (const auto& [id, oldChild] : oldById) {
                if (!newIds.contains(id)) {
                    patches.push_back(RemoveChildOp{newParent.getId(), id});
                }
            }
        }

        // Precondition: oldNode.getId() == newNode.getId() -- the caller
        // has already matched these as "the same node across renders".
        void diffNode(const VNode& oldNode, const VNode& newNode, std::vector<PatchOp>& patches) {
            if (oldNode.getOutput() == newNode.getOutput()) {
                return;
            }

            if (newNode.getOwnValue().has_value()) {
                // Value-bearing form control (TextInput/TextArea/
                // NumberInput/Slider) -- handled before the leaf/container
                // branch below, and unconditionally returns without ever
                // emitting a SetOutputOp for this node, regardless of what
                // else about `output` changed. See VNode::getOwnValue()'s
                // doc comment for the precondition this relies on.
                if (oldNode.getOwnStyle() != newNode.getOwnStyle()) {
                    patches.push_back(SetStyleOp{newNode.getId(), newNode.getOwnStyle()});
                }
                if (oldNode.getOwnAttributes() != newNode.getOwnAttributes()) {
                    patches.push_back(SetAttributesOp{newNode.getId(), newNode.getOwnAttributes()});
                }
                if (oldNode.getOwnValue() != newNode.getOwnValue()) {
                    patches.push_back(SetValueOp{newNode.getId(), *newNode.getOwnValue()});
                }
                return;
            }

            if (newNode.getChildren().empty()) {
                // Leaf whose content changed -- nothing to recurse into.
                patches.push_back(SetOutputOp{newNode.getId(), newNode.getOutput()});
                return;
            }

            // A container's own wrapper style, its own custom attributes,
            // and its children's content are independent axes -- any
            // subset can change in the same render (e.g. a Theme switch
            // touches both #app-root's own background and every child's
            // text color), so each gets checked and patched independently
            // rather than one implying the others.
            if (oldNode.getOwnStyle() != newNode.getOwnStyle()) {
                patches.push_back(SetStyleOp{newNode.getId(), newNode.getOwnStyle()});
            }
            if (oldNode.getOwnAttributes() != newNode.getOwnAttributes()) {
                patches.push_back(SetAttributesOp{newNode.getId(), newNode.getOwnAttributes()});
            }

            diffChildren(oldNode, newNode, patches);
        }
    } // namespace

    nlohmann::json toJson(const PatchOp& patch) {
        return std::visit(
            [](const auto& op) -> nlohmann::json {
                using Op = std::decay_t<decltype(op)>;
                if constexpr (std::is_same_v<Op, SetOutputOp>) {
                    return {{"op", "setOutput"}, {"target", op.targetId}, {"html", op.html}};
                } else if constexpr (std::is_same_v<Op, AddChildOp>) {
                    return {{"op", "addChild"},
                            {"parent", op.parentId},
                            {"target", op.targetId},
                            {"html", op.html}};
                } else if constexpr (std::is_same_v<Op, RemoveChildOp>) {
                    return {{"op", "removeChild"}, {"parent", op.parentId}, {"target", op.targetId}};
                } else if constexpr (std::is_same_v<Op, SetStyleOp>) {
                    return {{"op", "setStyle"}, {"target", op.targetId}, {"style", op.style}};
                } else if constexpr (std::is_same_v<Op, SetValueOp>) {
                    return {{"op", "setValue"}, {"target", op.targetId}, {"value", op.value}};
                } else if constexpr (std::is_same_v<Op, SetAttributesOp>) {
                    nlohmann::json attrs = nlohmann::json::object();
                    for (const auto& [name, value] : op.attributes) {
                        attrs[name] = value;
                    }
                    return {{"op", "setAttributes"}, {"target", op.targetId}, {"attributes", attrs}};
                }
            },
            patch);
    }

    std::vector<PatchOp> diffTrees(const VNode& oldTree, const VNode& newTree) {
        std::vector<PatchOp> patches;

        if (oldTree.getId() != newTree.getId()) {
            // The root itself was swapped for a different node -- there's
            // no shared parent id to address an Add/Remove against, so the
            // only meaningful patch is replacing the root's own content.
            patches.push_back(SetOutputOp{newTree.getId(), newTree.getOutput()});
            return patches;
        }

        diffNode(oldTree, newTree, patches);
        return patches;
    }
} // core
// lumina
