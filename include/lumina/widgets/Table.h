//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_TABLE_H
#define PROJECT_TABLE_H
#include <string>
#include <utility>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A simple data table: fixed column headers, rows of plain-text
    // cells. Like Row/Column, a stateless builder rebuilt fresh each
    // render -- it doesn't remember rows across calls. Each row renders
    // as its own keyed VNode child of the table body, addressed by
    // `rowId`, so diffTrees can add/remove/replace individual rows.
    class Table {
        public:
            Table(std::string id, std::vector<std::string> columns);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Table();

            // Appends a row. `rowId` must be stable and unique across
            // renders of the same logical row, so the diff engine treats
            // it as "same row, content changed" rather than
            // remove+add. `cells` should have one entry per column;
            // count mismatches aren't validated.
            Table& addRow(std::string rowId, std::vector<std::string> cells);

            // Visual properties for the outer <table> only -- header/cell
            // padding and the header's bottom border are fixed inline
            // styling, not exposed through Style yet.
            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            // Produces the VNode for this table's current rows.
            lumina::core::VNode build() const;

        private:
            std::string id;
            std::vector<std::string> columns;
            std::vector<std::pair<std::string, std::vector<std::string>>> rows;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_TABLE_H
