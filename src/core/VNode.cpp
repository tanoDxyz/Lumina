//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/core/VNode.h"

#include <utility>

namespace lumina::core {
    std::string escapeHtml(std::string_view text) {
        std::string escaped;
        escaped.reserve(text.size());
        for (char c : text) {
            switch (c) {
                case '&':  escaped += "&amp;";  break;
                case '<':  escaped += "&lt;";   break;
                case '>':  escaped += "&gt;";   break;
                case '"':  escaped += "&quot;"; break;
                case '\'': escaped += "&#39;";  break;
                default:   escaped += c;        break;
            }
        }
        return escaped;
    }

    VNode::VNode(std::string id, std::string output)
        : id(std::move(id)), output(std::move(output)) {}

    void VNode::setOutput(std::string newOutput) {
        output = std::move(newOutput);
    }

    void VNode::addChild(VNode child) {
        children.push_back(std::move(child));
    }

    void VNode::setOwnStyle(std::string style) {
        ownStyle = std::move(style);
    }

    void VNode::setOwnValue(std::string value) {
        ownValue = std::move(value);
    }

    void VNode::setOwnAttributes(std::vector<std::pair<std::string, std::string>> attributes) {
        ownAttributes = std::move(attributes);
    }
} // core
// lumina
