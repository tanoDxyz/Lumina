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
    // See Row.h's RowProps -- same shape, for Column's builder-body
    // constructor overload below.
    struct ColumnProps {
        std::string id;
        bool reverse = false;
        std::optional<float> gap;
    };

    // A vertical layout container: arranges children top-to-bottom via
    // CSS flexbox. Same design as Row with the flex direction flipped --
    // kept separate rather than sharing a base, for now.
    class Column : public lumina::core::ChildRegistrar {
        public:
            // `reverse` emits `flex-direction:column-reverse` -- see Row's
            // matching constructor param.
            explicit Column(std::string id, bool reverse = false);

            // Builder-body form -- see Row's matching constructor.
            Column(ColumnProps props, std::function<void()> body);

            // Registers this Column with the enclosing builder scope. See
            // Row::~Row().
            ~Column() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            // Appends `child`, returns *this for chaining:
            // column.addChild(a.build()).addChild(b.build()).
            Column& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to addChild().
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            // This column's visual properties -- see lumina::style::Style.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces the VNode: a <div> as a flex column, containing
            // every child's output in the order added.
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
