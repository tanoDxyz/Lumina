//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_CARD_H
#define PROJECT_CARD_H
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/Builder.h"
#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::layouts {
    // See Row.h's RowProps. No `reverse` -- Card's direction is always
    // column.
    struct CardProps {
        std::string id;
        std::optional<float> gap;
    };

    // A vertically-stacked panel with elevated-surface defaults baked in
    // (rounded corners, padding) -- a Column with a starting-point look.
    // Defaults are plain constants, not theme-derived -- pass a
    // Theme-derived Style via style() to theme it.
    class Card : public lumina::core::ChildRegistrar {
        public:
            explicit Card(std::string id);

            // Builder-body form -- see Row's matching constructor.
            Card(CardProps props, std::function<void()> body);

            // Registers this Card with the enclosing builder scope. See
            // Row::~Row().
            ~Card() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            Card& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to the same
            // storage addChild() uses.
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes().
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<lumina::core::VNode> children;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // layouts
// lumina

#endif //PROJECT_CARD_H
