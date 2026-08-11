//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_COLOR_H
#define PROJECT_COLOR_H
#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>

namespace lumina::style {
    // 8-bit-per-channel color with a separate float alpha -- keeps opacity
    // math plain float multiplication instead of integer rescaling.
    struct Color {
        std::uint8_t r = 0;
        std::uint8_t g = 0;
        std::uint8_t b = 0;
        float a = 1.0f;

        static Color rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
            return Color{r, g, b, 1.0f};
        }
        static Color rgba(std::uint8_t r, std::uint8_t g, std::uint8_t b, float a) {
            return Color{r, g, b, a};
        }

        // Parses a CSS hex color: "#RRGGBB" or shorthand "#RGB" (each
        // digit doubled -- "#f0a" -> "#ff00aa"), with or without the
        // leading '#'. Alpha is always 1.0 -- pair with withAlpha() for
        // translucency; #RRGGBBAA isn't parsed. Malformed input returns
        // black rather than throwing -- a color literal is trusted,
        // developer-authored input, not worth validating at runtime.
        static Color hex(std::string_view value) {
            if (!value.empty() && value.front() == '#') {
                value.remove_prefix(1);
            }
            auto digit = [](char c) -> std::uint8_t {
                if (c >= '0' && c <= '9') return static_cast<std::uint8_t>(c - '0');
                if (c >= 'a' && c <= 'f') return static_cast<std::uint8_t>(c - 'a' + 10);
                if (c >= 'A' && c <= 'F') return static_cast<std::uint8_t>(c - 'A' + 10);
                return 0;
            };
            auto byte = [&digit](char hi, char lo) -> std::uint8_t {
                return static_cast<std::uint8_t>((digit(hi) << 4) | digit(lo));
            };
            if (value.size() == 3) {
                return Color::rgb(byte(value[0], value[0]), byte(value[1], value[1]), byte(value[2], value[2]));
            }
            if (value.size() == 6) {
                return Color::rgb(byte(value[0], value[1]), byte(value[2], value[3]), byte(value[4], value[5]));
            }
            return Color::rgb(0, 0, 0);
        }

        bool operator==(const Color&) const = default;

        // A copy with a different alpha, same RGB -- for a translucent
        // variant (overlay, dimmed/disabled look) without re-deriving RGB.
        Color withAlpha(float newAlpha) const {
            return Color{r, g, b, newAlpha};
        }

        // A copy blended toward white/black by `amount` (clamped [0,1]; 0
        // = unchanged, 1 = pure white/black). Plain linear RGB
        // interpolation, not a perceptual blend -- good enough for
        // hover/pressed/muted variants. Alpha is preserved.
        Color lighten(float amount) const {
            const float t = std::clamp(amount, 0.0f, 1.0f);
            return Color{
                static_cast<std::uint8_t>(r + (255 - r) * t),
                static_cast<std::uint8_t>(g + (255 - g) * t),
                static_cast<std::uint8_t>(b + (255 - b) * t),
                a};
        }
        Color darken(float amount) const {
            const float t = std::clamp(amount, 0.0f, 1.0f);
            return Color{
                static_cast<std::uint8_t>(r * (1.0f - t)),
                static_cast<std::uint8_t>(g * (1.0f - t)),
                static_cast<std::uint8_t>(b * (1.0f - t)),
                a};
        }

        // "rgba(r,g,b,a)" -- valid everywhere CSS wants a color. std::format
        // (unlike std::to_string) prints a=1.0f as "1", not "1.000000" --
        // just for readable markup, not correctness.
        std::string toCss() const {
            return std::format("rgba({},{},{},{})", r, g, b, a);
        }
    };
} // style
// lumina

#endif //PROJECT_COLOR_H
