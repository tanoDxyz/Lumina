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
    // A simple data table: fixed column headers, rows of plain-text cells.
    // Like Row/Column, Table is a stateless builder called fresh on every
    // render (see main.cpp's buildDemoTree/render) -- it doesn't remember
    // rows across calls. What makes it more than a for-loop building a
    // Column of divs is that each row renders as its own keyed VNode child
    // of the table body, addressed by `rowId`, so lumina::core::diffTrees
    // can Add/Remove/replace individual rows the same way it already does
    // for the demo's item list -- see Table.cpp for exactly how that's
    // wired.
    class Table {
        public:
            Table(std::string id, std::vector<std::string> columns);

            // See Button::~Button()'s doc comment -- same mechanism.
            ~Table();

            // Appends a row. `rowId` must be stable and unique across
            // renders of the *same logical row* for the diff engine to
            // recognize it as "the same row, content maybe changed"
            // rather than "old row removed, new row added" -- same
            // requirement as the demo's item list ids (see main.cpp).
            // `cells` should have one entry per column; a mismatched count
            // is not validated here, it just renders however many `<td>`s
            // `cells` actually has.
            Table& addRow(std::string rowId, std::vector<std::string> cells);

            // This table's visual properties -- see lumina::style::Style.
            // Applies to the outer <table> element only; header/cell
            // padding and the header's bottom border are fixed inline
            // styling, not yet exposed through Style -- see Table.cpp.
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
