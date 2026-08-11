//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_TREE_H
#define PROJECT_TREE_H
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/EventBinding.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // An expandable/collapsible hierarchical list, the recursive
    // generalization of Expansion. A node's `expanded` flag is
    // caller-supplied: the app keeps its own State<std::set<std::string>>
    // of expanded node ids, rebuilds the Node tree from it each render,
    // and Tree just renders what it's handed. A collapsed node's children
    // are never sent to the client at all, not hidden-but-present.
    //
    // Three independent interactions, each its own click target (the
    // shared-target pattern from RadioGroup/Tabs): expanding/collapsing
    // (onToggle(), target = this tree's id), clicking a label
    // (onSelect(), target = id + "-select"), and toggling a checkbox
    // (onCheck(), target = id + "-check"). Separate targets because the
    // wire protocol's `value` is a single string, and an app that only
    // cares about selection shouldn't have to filter out toggle clicks.
    class Tree {
        public:
            struct Node {
                std::string id;
                std::string label;
                // Whether this node's children are currently rendered --
                // caller-supplied. Ignored for a leaf node.
                bool expanded = false;
                // Unset: no checkbox shown for this node. Set: shows a
                // checkbox in that state, togglable via onCheck().
                std::optional<bool> checked;
                std::vector<Node> children;
            };

            explicit Tree(std::string id);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Tree();

            // Adds one root-level node -- pass a fully-built Node
            // (children and all) rather than assembling it incrementally;
            // see tree_example.cpp.
            Tree& addNode(Node node);

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a node's chevron is clicked; `value` is that
            // node's id. The app flips that id's membership in its
            // expanded-ids state and re-renders.
            Tree& onToggle(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id, "click", std::move(handler));
                return *this;
            }

            // Fired when a node's label is clicked; `value` is that
            // node's id.
            Tree& onSelect(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-select", "click", std::move(handler));
                return *this;
            }

            // Fired when a node's checkbox is clicked; `value` is that
            // node's id. There's no on/off value in the payload -- this
            // is a toggle-by-id signal like onToggle(), not a native
            // checkbox change event; the app computes the new state
            // itself.
            Tree& onCheck(lumina::core::EventRouter::Handler handler) {
                lumina::core::registerHandlerWithCurrentEventRouter(id + "-check", "click", std::move(handler));
                return *this;
            }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<Node> roots;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TREE_H
