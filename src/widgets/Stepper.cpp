//
// Created by syed tanveer hussain on 10/08/2026.
//

#include "lumina/widgets/Stepper.h"

#include "lumina/core/Builder.h"

#include <algorithm>
#include <format>
#include <utility>

namespace lumina::widgets {
    namespace {
        // Fixed literals, same values (and same "no Theme dependency"
        // reasoning) Chart.cpp/LogPanel.cpp/NotificationCenter.cpp already
        // use -- kept visually consistent with the rest of this catalog's
        // status-color language.
        const lumina::style::Color kDoneColor = lumina::style::Color::rgb(0x5c, 0xb8, 0x5c);
        const lumina::style::Color kCurrentColor = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);

        constexpr float kCircleDiameter = 28.0f;
    } // namespace

    Stepper::Stepper(std::string id, std::vector<Step> steps, std::string currentStepId)
        : id(std::move(id)), steps(std::move(steps)), currentStepId(std::move(currentStepId)) {}

    Stepper::~Stepper() {
        lumina::core::registerWithCurrentParent(build());
    }

    Stepper::State Stepper::stateOf(const std::string& stepId) const {
        const auto currentIt = std::find_if(steps.begin(), steps.end(),
                                             [this](const Step& s) { return s.id == currentStepId; });
        const auto targetIt =
            std::find_if(steps.begin(), steps.end(), [&stepId](const Step& s) { return s.id == stepId; });
        if (targetIt == steps.end()) {
            return State::Upcoming;
        }
        if (currentIt == steps.end()) {
            // currentStepId doesn't match any known step -- every step is
            // still ahead of it, same "not an error" stance as an
            // out-of-range stepId itself.
            return State::Upcoming;
        }
        const auto currentIndex = std::distance(steps.begin(), currentIt);
        const auto targetIndex = std::distance(steps.begin(), targetIt);
        if (targetIndex < currentIndex) return State::Done;
        if (targetIndex == currentIndex) return State::Current;
        return State::Upcoming;
    }

    lumina::core::VNode Stepper::build() const {
        // A leaf, like Button/Label -- no children to preserve across a
        // style/attribute-only change, so this skips setOwnStyle()/
        // setOwnAttributes() entirely and always full-replaces via
        // setOutput, the same shape Button::build() itself uses.
        std::string html = "<div id=\"" + id + "\" class=\"lumina-stepper\" style=\"display:flex;align-items:flex-start;" +
                            lumina::core::escapeHtml(lumina::style::toCss(visualStyle)) + "\"" +
                            customAttributes.toHtml() + ">";

        for (std::size_t i = 0; i < steps.size(); ++i) {
            const auto& step = steps[i];
            const State state = stateOf(step.id);

            std::string circleColor;
            std::string circleContent;
            std::string circleTextColor = "#fff";
            switch (state) {
                case State::Done:
                    circleColor = kDoneColor.toCss();
                    circleContent = "&#10003;"; // checkmark
                    break;
                case State::Current:
                    circleColor = kCurrentColor.toCss();
                    circleContent = std::to_string(i + 1);
                    break;
                case State::Upcoming:
                default:
                    circleColor = "transparent";
                    circleContent = std::to_string(i + 1);
                    circleTextColor = "currentColor";
                    break;
            }

            html += "<div style=\"display:flex;flex-direction:column;align-items:center;flex:0 0 auto;"
                    "min-width:64px;\">";

            const std::string circleStyle = std::format(
                "width:{}px;height:{}px;border-radius:50%;display:flex;align-items:center;"
                "justify-content:center;font-size:13px;font-weight:600;box-sizing:border-box;"
                "background:{};color:{};border:2px solid {};",
                kCircleDiameter, kCircleDiameter, circleColor, circleTextColor,
                state == State::Upcoming ? "currentColor" : circleColor);

            if (state == State::Done) {
                // Only a Done step is clickable -- see onClick()'s own
                // doc comment for why Current/Upcoming render as plain,
                // inert markup instead of a disabled button.
                html += "<button type=\"button\" value=\"" + lumina::core::escapeHtml(step.id) +
                        "\" data-lumina-event=\"click\" data-lumina-target=\"" + id +
                        "\" style=\"" + circleStyle + "cursor:pointer;padding:0;font:inherit;\">" +
                        circleContent + "</button>";
            } else {
                html += "<div style=\"" + circleStyle + "opacity:" +
                        (state == State::Upcoming ? "0.5" : "1") + ";\">" + circleContent + "</div>";
            }

            html += "<span style=\"margin-top:6px;font-size:12px;text-align:center;opacity:" +
                    std::string(state == State::Upcoming ? "0.5" : "0.9") + ";\">" +
                    lumina::core::escapeHtml(step.label) + "</span>";
            html += "</div>";

            if (i + 1 < steps.size()) {
                // Connector to the next step -- "traversed" (this step is
                // Done) reads as the same done color; otherwise muted.
                // Vertically centered on the circle via a top margin
                // equal to half the circle's diameter.
                const std::string connectorColor = state == State::Done ? kDoneColor.toCss() : "currentColor";
                const std::string connectorOpacity = state == State::Done ? "1" : "0.2";
                html += std::format(
                    "<div style=\"flex:1 1 auto;height:2px;margin-top:{}px;background:{};opacity:{};\"></div>",
                    kCircleDiameter / 2.0f, connectorColor, connectorOpacity);
            }
        }

        html += "</div>";
        return lumina::core::VNode(id, std::move(html));
    }
} // widgets
// lumina
