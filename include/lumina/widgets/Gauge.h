//
// Created by syed tanveer hussain on 10/08/2026.
//

#ifndef PROJECT_GAUGE_H
#define PROJECT_GAUGE_H
#include <optional>
#include <string>
#include <vector>

#include "lumina/core/VNode.h"
#include "lumina/style/Attributes.h"
#include "lumina/style/Color.h"
#include "lumina/style/Style.h"

namespace lumina::widgets {
    // A radial single-value meter, rendered as server-side SVG (same
    // family as Chart/LiveChart). A semicircular track (optionally split
    // into colored threshold zones, speedometer-style), a needle pointing
    // at the current value, and a centered numeric readout.
    //
    // Purely a display widget -- reports no events; the server drives
    // `value` via whatever State<T> it's wired to and re-calls build().
    // Pairs naturally with Server::runEvery() for a live-updating gauge --
    // see gauge_example.cpp for both a manual and a live version.
    class Gauge {
        public:
            // One colored band on the track, from the previous zone's
            // upTo (or `min` for the first) through `upTo`. Zones must be
            // in ascending upTo order; leftover range not covered renders
            // as a plain neutral track.
            struct Zone {
                double upTo;
                lumina::style::Color color;
            };

            // `value` is expected in [min, max]; an out-of-range value is
            // a caller mistake, but the rendered needle/zones are still
            // clamped so a stray value can't point off the dial.
            Gauge(std::string id, double value, double min = 0.0, double max = 100.0, float widthPx = 180.0f,
                  float heightPx = 120.0f);

            // Same builder-DSL auto-attach mechanism as Chart::~Chart().
            ~Gauge();

            double getValue() const { return value; }
            Gauge& setValue(double newValue) { value = newValue; return *this; }

            // Replaces the threshold zones (see Zone). Empty (the
            // default) renders a plain neutral track.
            Gauge& setZones(std::vector<Zone> newZones) { zones = std::move(newZones); return *this; }

            // Appended after the numeric value, e.g. setUnit("%") reads
            // "42%", setUnit(" rpm") reads "1200 rpm". Empty (the
            // default) shows the bare number.
            Gauge& setUnit(std::string newUnit) { unit = std::move(newUnit); return *this; }

            lumina::style::Style& style() { return visualStyle; }
            const lumina::style::Style& style() const { return visualStyle; }

            // Extra HTML attributes beyond Style -- see Button::attributes()
            // for the full explanation.
            lumina::style::Attributes& attributes() { return customAttributes; }
            const lumina::style::Attributes& attributes() const { return customAttributes; }

            lumina::core::VNode build() const;

        private:
            std::string id;
            double value;
            double minValue;
            double maxValue;
            float widthPx;
            float heightPx;
            std::vector<Zone> zones;
            std::string unit;
            lumina::style::Style visualStyle;
            lumina::style::Attributes customAttributes;
    };
} // widgets
// lumina

#endif //PROJECT_GAUGE_H
