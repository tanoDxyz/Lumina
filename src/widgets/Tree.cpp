//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Tree.h"

#include "lumina/core/Builder.h"

#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Indent per depth level. A flat run of sibling <div> rows with
        // escalating padding-left aligns labels under their parents
        // without real DOM nesting.
        constexpr float kIndentPx = 18.0f;

        // Renders one node as a flat row, then recurses into children (if
        // expanded) as further sibling rows at depth+1. Deliberately not
        // nested <div>s -- hierarchy comes from padding-left alone, so
        // nesting the DOM would just add wrapper elements for no visual
        // gain. Each row is a keyed child of the tree's root VNode, so
        // expanding a node costs one AddChildOp per newly-visible row,
        // not a whole-tree replace.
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
            // equal-width blank space so labels still line up.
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

            // Label: its own click target, independent of the chevron --
            // selecting a node is different from expanding it.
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
