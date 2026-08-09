//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_COLUMN_H
#define PROJECT_COLUMN_H
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/Builder.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::layouts {
    // See Row.h's RowProps for the full rationale -- same shape, for
    // Column's builder-body constructor overload below.
    struct ColumnProps {
        std::string id;
        bool reverse = false;
        std::optional<float> gap;
    };

    // A vertical layout container: arranges its children top-to-bottom via
    // CSS flexbox. Same design as Row (see its comments) with the flex
    // direction flipped -- kept as a separate, symmetric class rather than
    // sharing a base with Row so each stays a plain, self-contained
    // building block for now; worth revisiting if a third direction
    // (wrap, grid, ...) shows up later.
    class Column : public lumina::core::ChildRegistrar {
        public:
            // `reverse` emits `flex-direction:column-reverse` -- see
            // Row's matching constructor param for the full rationale.
            explicit Column(std::string id, bool reverse = false);

            // Builder-body form -- see Row's matching constructor for the
            // full mechanism explanation.
            Column(ColumnProps props, std::function<void()> body);

            // See Row::~Row()'s doc comment -- same reasoning, registers
            // this Column with whatever enclosing builder scope is active.
            ~Column() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            // Appends `child` to this column and returns *this so calls can
            // be chained: column.addChild(a.build()).addChild(b.build()).
            Column& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to the same
            // storage addChild() uses.
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            // This column's visual properties -- see lumina::style::Style.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces the VNode for this column: a <div> laid out as a
            // flex column, whose output is the concatenation of every
            // child's output in the order they were added.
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

#endif //PROJECT_COLUMN_H
