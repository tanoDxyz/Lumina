//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/widgets/Table.h"

#include "lumina/core/Builder.h"

#include <utility>

namespace lumina::widgets {
    Table::Table(std::string id, std::vector<std::string> columns)
        : id(std::move(id)), columns(std::move(columns)) {}

    Table::~Table() {
        lumina::core::registerWithCurrentParent(build());
    }

    Table& Table::addRow(std::string rowId, std::vector<std::string> cells) {
        rows.emplace_back(std::move(rowId), std::move(cells));
        return *this;
    }

    lumina::core::VNode Table::build() const {
        // "currentColor" picks up the table's resolved text color
        // (inherited, or set via style().textColor) without needing a
        // Theme dependency.
        std::string headHtml = "<thead><tr>";
        for (const auto& column : columns) {
            headHtml += "<th style=\"text-align:left;padding:4px 8px;"
                        "border-bottom:1px solid currentColor;\">" +
                        lumina::core::escapeHtml(column) + "</th>";
        }
        headHtml += "</tr></thead>";

        // Each row is its own VNode, keyed by `id + "-row-" + rowId` and
        // a child of `tbody` -- lets diffTrees add/remove/replace one row
        // without touching the rest of the table.
        const std::string tbodyId = id + "-tbody";
        std::string bodyHtml = "<tbody id=\"" + tbodyId + "\">";
        lumina::core::VNode tbody(tbodyId, {});
        for (const auto& [rowId, cells] : rows) {
            const std::string rowElementId = id + "-row-" + rowId;
            std::string rowHtml = "<tr id=\"" + rowElementId + "\">";
            for (const auto& cell : cells) {
                rowHtml += "<td style=\"padding:4px 8px;\">" + lumina::core::escapeHtml(cell) + "</td>";
            }
            rowHtml += "</tr>";

            bodyHtml += rowHtml;
            tbody.addChild(lumina::core::VNode(rowElementId, std::move(rowHtml)));
        }
        bodyHtml += "</tbody>";
        tbody.setOutput(bodyHtml);

        std::string html = "<table id=\"" + id + "\" class=\"lumina-table\"";
        const std::string css = lumina::style::toCss(visualStyle);
        if (!css.empty()) {
            html += " style=\"" + lumina::core::escapeHtml(css) + "\"";
        }
        html += customAttributes.toHtml() + ">" + headHtml + tbody.getOutput() + "</table>";

        lumina::core::VNode table(id, std::move(html));
        table.setOwnStyle(css);
        table.setOwnAttributes(customAttributes.getEntries());
        table.addChild(std::move(tbody));
        return table;
    }
} // widgets
// lumina
