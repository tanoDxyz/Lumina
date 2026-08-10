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
    // A radial single-value meter -- plain SVG generated server-side, the
    // same family as Chart/LiveChart (see Chart.h's own doc comment for
    // why SVG-from-C++ rather than a client charting library; everything
    // said there applies here too). A semicircular track (optionally
    // split into colored threshold zones, speedometer-style), a needle
    // pointing at the current value, and a centered numeric readout.
    // Purely a display widget -- like ProgressBar/Badge, it reports no
    // events of its own; the server drives `value` via whatever State<T>
    // it's wired to and calls build() again. Pairs naturally with
    // Server::runEvery() for a live-updating gauge, the same way
    // LiveChart does -- see gauge_example.cpp for both a manual
    // (slider-driven) and a live version side by side.
    class Gauge {
        public:
            // One colored band on the track, covering (previous zone's
            // upTo, or `min` for the first zone] through `upTo`. Zones
            // are expected in ascending `upTo` order and need not cover
            // the whole [min, max] range -- whatever's left over renders
            // as a plain neutral track, the same "a normal state to be
            // in, not an error" stance Chart's own out-of-range handling
            // takes elsewhere in this catalog.
            struct Zone {
                double upTo;
                lumina::style::Color color;
            };

            // `value` is expected in [min, max] -- an out-of-range value
            // is a caller mistake (same trust level as ProgressBar's own
            // unclamped input) but the rendered needle/zones are still
            // clamped so a stray value can't point off the dial.
            Gauge(std::string id, double value, double min = 0.0, double max = 100.0, float widthPx = 180.0f,
                  float heightPx = 120.0f);

            // See Chart::~Chart()'s doc comment -- same builder-DSL
            // auto-attach mechanism.
            ~Gauge();

            double getValue() const { return value; }
            Gauge& setValue(double newValue) { value = newValue; return *this; }

            // Replaces the threshold zones entirely -- see Zone's own doc
            // comment. An empty list (the default) renders a single
            // plain neutral track, same look as ProgressBar's own default.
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
