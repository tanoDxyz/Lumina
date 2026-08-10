//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Tree.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Indent per depth level -- a leaf at depth 0 and an expanded
        // grandchild at depth 2 both need their labels to visually align
        // under their respective parents; a flat run of sibling <div>
        // rows with escalating padding-left achieves that without any
        // real DOM nesting (see renderNode()'s own comment on why).
        constexpr float kIndentPx = 18.0f;

        // Renders one node as a single flat row, then -- if it has
        // children and is expanded -- recurses into them as further
        // sibling rows at depth+1. Deliberately NOT nested <div>s per
        // level: visual hierarchy comes entirely from padding-left, so
        // there's no reason to also nest the DOM/VNode tree to match --
        // that would only add wrapper elements the diff engine has to
        // walk through for zero visual benefit. Each row is its own
        // keyed child of the tree's root VNode (appended to `treeNode`),
        // so expanding a deep node costs exactly one AddChildOp per
        // newly-visible row, not a whole-tree replace.
        void renderNode(const std::string& treeId, const Tree::Node& node, int depth,
                         std::string& html, lumina::core::VNode& treeNode) {
            const std::string rowId = treeId + "-row-" + node.id;
            const bool hasChildren = !node.children.empty();
            const float indent = static_cast<float>(depth) * kIndentPx;

            std::string rowHtml = std::format(
                "<div id=\"{}\" style=\"display:flex;align-items:center;gap:6px;padding:3px 6px;"
                "padding-left:{}px;\">",
                rowId, indent + 6.0f);

            // Chevron: only nodes with children get one; a leaf gets an
            // equal-width blank space instead, so every label at a given
            // depth still lines up regardless of which siblings happen
            // to be expandable.
            if (hasChildren) {
                rowHtml += std::format(
                    "<button type=\"button\" value=\"{}\" data-lumina-event=\"click\" data-lumina-target=\"{}\" "
                    "style=\"width:16px;height:16px;padding:0;border:none;background:none;cursor:pointer;"
                    "color:inherit;font:inherit;display:inline-flex;align-items:center;justify-content:center;"
                    "transition:transform 0.15s;transform:rotate({}deg);\">&#9656;</button>",
                    lumina::core::escapeHtml(node.id), treeId, node.expanded ? 90 : 0);
            } else {
                rowHtml += "<span style=\"display:inline-block;width:16px;\"></span>";
            }

            // Checkbox: only nodes that opted in via Node::checked.
            if (node.checked) {
                rowHtml += std::format(
                    "<button type=\"button\" value=\"{}\" data-lumina-event=\"click\" "
                    "data-lumina-target=\"{}-check\" style=\"width:14px;height:14px;padding:0;"
                    "border:1px solid currentColor;border-radius:3px;background:none;cursor:pointer;"
                    "color:inherit;font-size:10px;line-height:12px;\">{}</button>",
                    lumina::core::escapeHtml(node.id), treeId, *node.checked ? "&#10003;" : "");
            }

            // Label: its own click target, independent of the chevron's
            // -- selecting a node is a different action from expanding
            // it (see Tree.h's onSelect()/onToggle() doc comments).
            rowHtml += std::format(
                "<button type=\"button\" value=\"{}\" data-lumina-event=\"click\" data-lumina-target=\"{}-select\" "
                "style=\"border:none;background:none;cursor:pointer;color:inherit;font:inherit;text-align:left;"
                "padding:2px 4px;\">{}</button>",
                lumina::core::escapeHtml(node.id), treeId, lumina::core::escapeHtml(node.label));

            rowHtml += "</div>";
            html += rowHtml;
            treeNode.addChild(lumina::core::VNode(rowId, rowHtml));

            if (hasChildren && node.expanded) {
                for (const auto& child : node.children) {
                    renderNode(treeId, child, depth + 1, html, treeNode);
                }
            }
        }
    } // namespace

    Tree::Tree(std::string id) : id(std::move(id)) {}

    Tree::~Tree() {
        lumina::core::registerWithCurrentParent(build());
    }

    Tree& Tree::addNode(Node node) {
        roots.push_back(std::move(node));
        return *this;
    }

    lumina::core::VNode Tree::build() const {
        std::string html = "<div id=\"" + id + "\" class=\"lumina-tree\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">";

        lumina::core::VNode node(id, {});
        for (const auto& root : roots) {
            renderNode(id, root, 0, html, node);
        }

        html += "</div>";
        node.setOutput(html);
        node.setOwnStyle(css);
        node.setOwnAttributes(customAttributes.getEntries());
        return node;
    }
} // widgets
// lumina
