//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_ROW_H
#define PROJECT_ROW_H
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/Builder.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::layouts {
    // Designated-initializer props for Row's builder-body constructor
    // below -- a plain aggregate so `RowProps{.id = "controls", .gap = 12}`
    // works. Only the common up-front properties are here; the rest
    // (background, padding, alignItems, ...) is reachable via .style()
    // after construction.
    struct RowProps {
        std::string id;
        bool reverse = false;
        std::optional<float> gap;
    };

    // A horizontal layout container: arranges children left-to-right via
    // CSS flexbox.
    //
    // Row holds pre-built VNodes, not widgets -- it arranges already-
    // rendered nodes (e.g. the result of Button::build()), same as most
    // UI frameworks' layout types.
    class Row : public lumina::core::ChildRegistrar {
        public:
            // `reverse` emits `flex-direction:row-reverse` -- children
            // render right-to-left. A constructor flag, not a Style field,
            // since direction is already owned by "Row vs Column."
            explicit Row(std::string id, bool reverse = false);

            // Builder-body form: children constructed inside `body`
            // attach automatically -- no explicit addChild() needed -- as
            // long as each is a bare temporary statement, e.g.:
            //
            //   Row row(RowProps{.id = "controls", .gap = 12}, [] {
            //       Button("inc-btn", "Increment");
            //       Picker("mode-picker", {{"a", "Mode A"}}, "a");
            //   });
            //
            // Mechanically: pushes itself as "current parent" (see
            // lumina::core::BuilderScope) for the duration of `body`; each
            // widget's destructor then registers its build() output with
            // whatever parent is current. See Builder.h for the full
            // mechanism and its limits.
            Row(RowProps props, std::function<void()> body);

            // Registers this row's build() output with the enclosing
            // builder scope, if any -- lets a Row nest inside another
            // Row/Column/Card's builder body like any leaf widget. No-op
            // outside an active scope.
            ~Row() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            // Appends `child`, returns *this for chaining:
            // row.addChild(a.build()).addChild(b.build()).
            Row& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to addChild().
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            // This row's visual properties -- see lumina::style::Style.
            // `gap`/`alignItems`/`justifyContent` matter most for a flex
            // container; the rest apply too, like any styled element.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces the VNode: a <div> as a flex row, containing every
            // child's output in the order added.
            lumina::core::VNode build() const;

        private:
            std::string id;
            bool reverse;
            std::vector<lumina::core::VNode> children;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // layouts
// lumina

#endif //PROJECT_ROW_H
