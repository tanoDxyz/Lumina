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
    // Designated-initializer construction props for Row's builder-body
    // constructor overload below -- deliberately a plain aggregate (no
    // constructor, no private members), since that's what makes
    // `RowProps{.id = "controls", .gap = 12}` valid C++20 designated-
    // initializer syntax at all. Only the handful of properties common
    // enough to want set up front are here; everything else (background,
    // padding, alignItems, ...) is still reachable via .style() after
    // construction, same as always.
    struct RowProps {
        std::string id;
        bool reverse = false;
        std::optional<float> gap;
    };

    // A horizontal layout container: arranges its children left-to-right
    // via CSS flexbox.
    //
    // Row holds pre-built VNodes, not widgets themselves -- it only knows
    // how to arrange already-rendered nodes (e.g. the result of calling
    // Button::build()), the same way a layout in most UI frameworks
    // composes child views rather than knowing how to render arbitrary
    // widget types itself.
    class Row : public lumina::core::ChildRegistrar {
        public:
            // `reverse` emits `flex-direction:row-reverse` instead of
            // `row` -- children render right-to-left in source order
            // rather than left-to-right. A constructor flag, not a Style
            // field: direction is already owned structurally by "Row vs
            // Column," so this just covers the one remaining CSS
            // flex-direction variant that choice alone can't express.
            explicit Row(std::string id, bool reverse = false);

            // The builder-body form: children constructed inside `body`
            // attach themselves automatically -- no explicit addChild()
            // needed -- as long as each is a bare temporary statement,
            // e.g.:
            //
            //   Row row(RowProps{.id = "controls", .gap = 12}, [] {
            //       Button("inc-btn", "Increment");
            //       Picker("mode-picker", {{"a", "Mode A"}}, "a");
            //   });
            //
            // Mechanically: this constructor pushes itself as the
            // "current parent" (see lumina::core::BuilderScope) for the
            // duration of `body`, and every widget's destructor -- which
            // runs when a bare-temporary statement like `Button(...);`
            // ends, *after* any fluent .setX() calls on it have already
            // run -- registers its own build() output with whatever
            // parent is current at that moment. See Builder.h's own doc
            // comments for the full mechanism and its scope limits.
            Row(RowProps props, std::function<void()> body);

            // Registers this row's own build() output with whatever
            // *enclosing* builder scope is active when this Row itself
            // goes out of scope -- what lets a Row be nested inside
            // another Row/Column/Card's builder body as just another bare
            // statement, the same as any leaf widget. A no-op outside any
            // active scope, so this is fully safe for a Row built (and
            // kept alive) the traditional, explicit way too.
            ~Row() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            // Appends `child` to this row and returns *this so calls can be
            // chained: row.addChild(a.build()).addChild(b.build()).
            Row& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to the same
            // storage addChild() uses -- see the Props+body constructor
            // above.
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            // This row's visual properties -- see lumina::style::Style.
            // `gap`/`alignItems`/`justifyContent` are the ones that
            // actually matter for a flex container; the rest (background,
            // border, padding...) apply too, exactly like any other
            // styled element.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces the VNode for this row: a <div> laid out as a flex
            // row, whose output is the concatenation of every child's
            // output in the order they were added.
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
