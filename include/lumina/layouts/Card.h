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
    // See Row.h's RowProps for the full rationale. No `reverse` here --
    // Card's direction is always column, there's no variant to pick.
    struct CardProps {
        std::string id;
        std::optional<float> gap;
    };

    // A vertically-stacked panel with sensible elevated-surface defaults
    // baked in (rounded corners, comfortable padding) -- functionally a
    // Column with a starting-point look, since "a card" is what
    // developers reach for by name when they mean "a padded, bordered
    // section," the same reasoning behind Switch vs. Checkbox and Badge
    // vs. Label. Defaults are plain constants, not theme-derived (unlike
    // lumina::style::presets::surface, Card doesn't depend on Theme) --
    // pass a Theme-derived Style via style() to theme it, same as any
    // other widget/layout.
    class Card : public lumina::core::ChildRegistrar {
        public:
            explicit Card(std::string id);

            // Builder-body form -- see Row's matching constructor for the
            // full mechanism explanation.
            Card(CardProps props, std::function<void()> body);

            // See Row::~Row()'s doc comment -- same reasoning, registers
            // this Card with whatever enclosing builder scope is active.
            ~Card() override;

            const std::string& getId() const { return id; }
            const std::vector<lumina::core::VNode>& getChildren() const { return children; }

            Card& addChild(lumina::core::VNode child);

            // ChildRegistrar: routes a builder-body child to the same
            // storage addChild() uses.
            void registerChild(lumina::core::VNode child) override { addChild(std::move(child)); }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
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
