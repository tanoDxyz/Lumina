// Tree: a small file-tree browser -- expand/collapse folders, select a
// file, check off a few files -- over one State<std::set<std::string>>
// each for expanded/checked ids plus one State<std::string> for the
// selected id. Same shape as button_example.cpp's own top comment
// describes for every widget-gallery example: runTreeDsl() and
// runTreeExplicit() build and serve the identical app two different
// ways, and main() picks between them via `--style=dsl|explicit`
// (default: dsl) using the shared dispatcher in support/ExampleCli.h.
//
// A node's `expanded`/`checked` fields are recomputed from the current
// State every render (see Tree.h's own top comment for why that's the
// caller's job, not this widget's) -- buildFileTree() below is that
// recomputation, called fresh each time buildUi() runs.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Column.h"
#include "lumina/net/Server.hpp"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Tree.h"

#include "support/ExampleCli.h"

#include <set>
#include <string>
#include <utility>
#include <vector>

using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::widgets::Label;
using lumina::widgets::Tree;

namespace {
    Tree::Node makeFolder(std::string id, std::string label, const std::set<std::string>& expandedIds,
                           std::vector<Tree::Node> children) {
        const bool expanded = expandedIds.contains(id);
        return Tree::Node{.id = std::move(id), .label = std::move(label), .expanded = expanded,
                           .children = std::move(children)};
    }

    Tree::Node makeFile(std::string id, std::string label, const std::set<std::string>& checkedIds) {
        const bool checked = checkedIds.contains(id);
        return Tree::Node{.id = std::move(id), .label = std::move(label), .checked = checked};
    }

    // Rebuilt fresh every render from whatever's currently in
    // expandedIds/checkedIds -- the static shape (which files exist,
    // under which folders) is hardcoded here since this is a demo, but a
    // real app would build this the same way from its own data source.
    std::vector<Tree::Node> buildFileTree(const std::set<std::string>& expandedIds,
                                           const std::set<std::string>& checkedIds) {
        std::vector<Tree::Node> roots;
        roots.push_back(makeFolder(
            "src", "src", expandedIds,
            {
                makeFolder("src/core", "core", expandedIds,
                           {
                               makeFile("src/core/VNode.h", "VNode.h", checkedIds),
                               makeFile("src/core/VNode.cpp", "VNode.cpp", checkedIds),
                           }),
                makeFolder("src/widgets", "widgets", expandedIds,
                           {
                               makeFile("src/widgets/Button.h", "Button.h", checkedIds),
                               makeFile("src/widgets/Button.cpp", "Button.cpp", checkedIds),
                               makeFile("src/widgets/Tree.h", "Tree.h", checkedIds),
                           }),
            }));
        roots.push_back(makeFile("README.md", "README.md", checkedIds));
        roots.push_back(makeFile("CMakeLists.txt", "CMakeLists.txt", checkedIds));
        return roots;
    }

    int runTreeDsl(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::set<std::string>> expandedIds(std::set<std::string>{"src"});
        lumina::core::State<std::set<std::string>> checkedIds(std::set<std::string>{});
        lumina::core::State<std::string> selectedId("");

        auto buildUi = [&] {
            return Column(ColumnProps{.id = "app-root", .gap = 16}, [&] {
                Label("selected-label",
                      "Selected: " + (selectedId.get().empty() ? std::string("(none)") : selectedId.get()));
                Label("checked-label", "Checked: " + std::to_string(checkedIds.get().size()) + " file(s)");

                // Wrapped in its own block so this named local registers
                // with the Column right here, not silently at the end of
                // the outer lambda -- see listview_example.cpp's own top
                // comment for the identical reasoning.
                {
                    Tree tree("file-tree");
                    for (auto& root : buildFileTree(expandedIds.get(), checkedIds.get())) {
                        tree.addNode(std::move(root));
                    }
                    tree.onToggle([&](const std::string& nodeId) {
                        expandedIds.update([&nodeId](std::set<std::string> ids) {
                            if (!ids.erase(nodeId)) ids.insert(nodeId);
                            return ids;
                        });
                    });
                    tree.onSelect([&](const std::string& nodeId) { selectedId.set(nodeId); });
                    tree.onCheck([&](const std::string& nodeId) {
                        checkedIds.update([&nodeId](std::set<std::string> ids) {
                            if (!ids.erase(nodeId)) ids.insert(nodeId);
                            return ids;
                        });
                    });
                }
            }).build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, expandedIds, checkedIds, selectedId);

        server.runWithSignalHandling();
        return 0;
    }

    // Explicit version: the exact same app, built the traditional way.
    // Produces an identical VNode tree and identical wire behavior;
    // compare against runTreeDsl() line for line.
    int runTreeExplicit(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        lumina::core::State<std::set<std::string>> expandedIds(std::set<std::string>{"src"});
        lumina::core::State<std::set<std::string>> checkedIds(std::set<std::string>{});
        lumina::core::State<std::string> selectedId("");

        auto buildUi = [&] {
            Label selectedLabel(
                "selected-label", "Selected: " + (selectedId.get().empty() ? std::string("(none)") : selectedId.get()));
            Label checkedLabel("checked-label", "Checked: " + std::to_string(checkedIds.get().size()) + " file(s)");

            Tree tree("file-tree");
            for (auto& root : buildFileTree(expandedIds.get(), checkedIds.get())) {
                tree.addNode(std::move(root));
            }
            tree.onToggle([&](const std::string& nodeId) {
                expandedIds.update([&nodeId](std::set<std::string> ids) {
                    if (!ids.erase(nodeId)) ids.insert(nodeId);
                    return ids;
                });
            });
            tree.onSelect([&](const std::string& nodeId) { selectedId.set(nodeId); });
            tree.onCheck([&](const std::string& nodeId) {
                checkedIds.update([&nodeId](std::set<std::string> ids) {
                    if (!ids.erase(nodeId)) ids.insert(nodeId);
                    return ids;
                });
            });

            Column root("app-root");
            root.style().gap = 16;
            root.addChild(selectedLabel.build());
            root.addChild(checkedLabel.build());
            root.addChild(tree.build());
            return root.build();
        };

        lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
        server.renderOn(buildUi, expandedIds, checkedIds, selectedId);

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    return lumina::examples::runWithStyleFlag(argc, argv, runTreeDsl, runTreeExplicit);
}
