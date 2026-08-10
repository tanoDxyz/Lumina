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
    // An expandable/collapsible hierarchical list. Server-driven, same
    // philosophy as Expansion (which this is the recursive generalization
    // of): a node's `expanded` flag is caller-supplied data, not state
    // this widget owns itself -- the application keeps its own
    // State<std::set<std::string>> of expanded node ids, rebuilds the
    // Node tree from it fresh every render (setting each node's
    // `expanded` by membership test), and Tree just renders whatever
    // it's handed. A collapsed node's children are never sent to the
    // client at all -- not hidden-but-present -- the same "collapsed
    // means absent from the wire" stance Expansion's own body takes.
    //
    // Three independent interactions, each its own click target (see
    // RadioGroup/Tabs's own doc comments for the "<button value=nodeId>
    // reporting to one shared target id" mechanism this reuses):
    // expanding/collapsing a node with children (onToggle(), target =
    // this tree's own id), clicking a node's label (onSelect(), target =
    // id + "-select"), and toggling a node's optional checkbox
    // (onCheck(), target = id + "-check"). Three separate targets, not
    // one event carrying a compound value, because the wire protocol's
    // `value` is a single string per message (see EventRouter.h) and
    // these three things need to stay independently wireable -- an app
    // that only cares about selection shouldn't have to filter out
    // toggle clicks from one merged handler.
    class Tree {
        public:
            struct Node {
                std::string id;
                std::string label;
                // Whether this node's children (if any) are currently
                // rendered -- caller-supplied, see this class's own doc
                // comment for why. Meaningless (ignored) for a leaf node.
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
            // (children and all, via aggregate/designated initialization)
            // rather than assembling it incrementally; see
            // tree_example.cpp for the shape this looks like in practice.
            Tree& addNode(Node node);

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Fired when a node with children is expanded/collapsed
            // (its chevron is clicked); `value` is that node's id. The
            // application is expected to flip that id's membership in
            // whatever State<std::set<std::string>> it's tracking
            // expanded ids with and re-render -- see this class's own
            // top comment.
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

            // Fired when a node's checkbox (only present on nodes whose
            // `checked` is set) is clicked; `value` is that node's id.
            // The application reads the *new* state itself (it already
            // knows the old one) the same way it already tracks expanded
            // ids -- there is no separate on/off value in the payload,
            // this is a toggle-by-id signal like onToggle(), not a
            // native checkbox's own change event.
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
