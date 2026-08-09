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
    // 8-bit-per-channel color with a separate float alpha, rather than
    // packing alpha into the same 0-255 range -- keeps opacity math plain
    // float multiplication instead of integer rescaling.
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

        // Parses a CSS-style hex color: "#RRGGBB" or the 3-digit
        // shorthand "#RGB" (each digit doubled -- "#f0a" means
        // "#ff00aa"), with or without the leading '#'. Alpha is always
        // 1.0 -- pair with withAlpha() for translucency, the same
        // separation CSS itself only closed with the later (and less
        // universally supported) #RRGGBBAA form, which this deliberately
        // doesn't parse. Malformed input (wrong length, non-hex digits)
        // returns black rather than throwing -- a color literal is
        // developer-authored, trusted input, the same trust level as
        // every other Style literal in this codebase, not something
        // worth validating at runtime.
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

        // A copy with a different alpha, same RGB -- the common case of
        // wanting a translucent variant of an existing color (an overlay,
        // a dimmed/disabled look) without re-deriving its RGB from
        // scratch.
        Color withAlpha(float newAlpha) const {
            return Color{r, g, b, newAlpha};
        }

        // A copy blended toward white/black by `amount` (clamped to
        // [0,1]; 0 returns this color unchanged, 1 returns pure white/
        // black). Plain linear interpolation in RGB space, not a
        // perceptual blend (no HSL/Lab conversion) -- good enough for
        // deriving hover/pressed/muted variants of a theme color without
        // pulling in real color-science machinery, which nothing here
        // needs. Alpha is preserved.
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

        // "rgba(r,g,b,a)" -- the one color syntax that's valid everywhere
        // CSS wants a color, whether or not alpha is 1. std::format (not
        // std::to_string, which fixes 6 decimal places on a float) gives
        // the shortest round-trippable representation, so a=1.0f prints as
        // "1", not "1.000000" -- matters here purely for readability of the
        // generated markup, not correctness.
        std::string toCss() const {
            return std::format("rgba({},{},{},{})", r, g, b, a);
        }
    };
} // style
// lumina

#endif //PROJECT_COLOR_H
