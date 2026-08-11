//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/style/Attributes.h"

#include "lumina/core/VNode.h"

#include <algorithm>

namespace lumina::style {
    Attributes& Attributes::set(std::string name, std::string value) {
        for (auto& [key, existing] : entries) {
            if (key == name) {
                existing = std::move(value);
                return *this;
            }
        }
        entries.emplace_back(std::move(name), std::move(value));
        return *this;
    }

    Attributes& Attributes::remove(const std::string& name) {
        std::erase_if(entries, [&name](const auto& entry) { return entry.first == name; });
        return *this;
    }

    const std::string* Attributes::get(const std::string& name) const {
        for (const auto& [key, value] : entries) {
            if (key == name) return &value;
        }
        return nullptr;
    }

    std::string Attributes::toHtml() const {
        if (entries.empty()) {
            return {};
        }
        std::string html;
        std::string keys;
        for (const auto& [name, value] : entries) {
            // `name` is escaped too, not just `value` -- a no-op for
            // legitimate calls, but set() doesn't stop `name` being built
            // from untrusted data, and an unescaped `"` would break out
            // of the attribute.
            const std::string escapedName = lumina::core::escapeHtml(name);
            html += " " + escapedName + "=\"" + lumina::core::escapeHtml(value) + "\"";
            keys += (keys.empty() ? "" : " ") + escapedName;
        }
        html += " data-lumina-attr-keys=\"" + lumina::core::escapeHtml(keys) + "\"";
        return html;
    }
} // style
// lumina
