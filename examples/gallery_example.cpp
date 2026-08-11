// The widget gallery: every one of Lumina's widgets, wired to real
// server-side State<T>, in a single running app. Unlike the other files in
// examples/, this one has no `--style=dsl|explicit` flag -- it's the
// "kitchen sink" capstone showing a real page built from this catalog, not
// a style comparison.
//
// Deliberately modular: runGallery() at the bottom is the only thing that
// loads config, owns State<T>/long-lived widgets, constructs the Server,
// and runs it -- it never builds a widget itself. Everything visible comes
// from a small buildXyz() function per section, each taking one
// GalleryContext and returning a VNode, with buildGalleryUi() calling all
// of them and assembling the result.
//
// Each buildXyz() function uses the Builder DSL for its own children, but
// builds its own top-level Card/Row as a named local and returns
// `.build()` explicitly rather than letting it auto-register: these
// functions are called from outside any active builder scope, so there's
// nothing for that destructor to double-register into. Widgets that build
// contents in a variable-length loop (Tree, Timeline, Table, Breadcrumb)
// use a named local wrapped in its own `{ }` scope for the same reason.
//
// Structure, top to bottom:
//   - Theme Card: a RadioGroup switching the whole page between a dark
//     and a light Theme -- every widget below reads its colors from
//     whichever is active, so this restyles the entire page.
//   - Header: a click counter (Button + Tooltip + Label) and a mode Picker.
//   - GlowButton Card: a custom widget built without touching Button.h at
//     all -- a click toggles its pulse animation.
//   - Item list: Buttons that add/remove Labels from a Column -- the only
//     part of this demo exercising AddChildOp/RemoveChildOp; everything
//     else here only changes an existing node's text/style/value.
//   - A live connections Table.
//   - Profile Card: Avatar, TextInput, Checkbox, Switch, Slider,
//     ProgressBar (tracking the slider), Divider, RadioGroup, Badge,
//     Spinner, removable Chips, NumberInput, a
//     DatePicker/TimePicker/ColorPicker row, and TextArea.
//   - Advanced Card: Tabs, Expansion, a Dialog (only added to the tree
//     while open), and a Menu.
//   - Links row: two Image widgets and two Link widgets.
//   - Charts Card: a Line and a Bar Chart over the same dataset, both
//     plain server-side SVG (see Chart.h), fed from the same `items`
//     State the item list above uses, so adding/removing an item redraws
//     both through the ordinary diff/patch path.
//   - A virtualized ListView over 200 rows.
//   - Tree Card: a small file browser (expand/collapse, check, select),
//     all state living in FormState the same way every widget here does.
//   - Stepper Card: a 4-step checkout wizard with Back/Next, plus
//     click-to-jump-back on any already-Done step.
//   - Meters Card: a Gauge tracking the Profile card's own volume value,
//     next to a click-to-set Rating.
//   - Knob Card: a rotary input built on the pointer-drag primitive (see
//     Knob.h) -- click and drag to set its value.
//   - Splitter Card: draggable/resizable panes, each holding a real
//     interactive widget of its own.
//   - Breadcrumb Card: a growable path trail with "Go deeper"/"Go to
//     root" buttons, exercising truncation past maxVisible.
//   - Calendar Card: a month grid on the server's current month, with
//     prev/next navigation and click-to-select.
//   - Autocomplete Card: live-filtered search over this catalog's own
//     widget names, built on the live `input` event rather than "change".
//   - TagInput Card: a trailing comma commits the draft as a new tag.
//   - SortableList Card: drag to reorder items.
//   - Alert Card: a persistent, dismissible warning message.
//   - Combobox Card: TextInput + Menu, accepting free text the option
//     list doesn't constrain.
//   - Timeline Card: a deploy-activity feed that grows one click at a
//     time, alternating theme colors per entry.
//   - FileUpload Card: a native file picker reporting through a real HTTP
//     POST (see FileUpload.h and Server::onUpload()) rather than the
//     WebSocket patch pipeline every other widget here uses.
//   - LiveChart Card and LogPanel Card: the one part of this page driven
//     by a timer instead of user interaction. `metrics`/`log` are
//     long-lived objects owned by runGallery() itself, not rebuilt fresh
//     from State<T> like everything else here -- see LiveChart.h's/
//     LogPanel.h's own doc comments for why. One shared
//     Server::runEvery() tick drives both.
//   - A NotificationCenter overlay (position:fixed): toasts pushed by
//     real actions elsewhere on the page (adding/removing an item,
//     switching theme), auto-dismissed via its own runEvery() sweep.
//
// Every interactive widget's handler is registered at its own construction
// site via `.onClick()`/`.onChange()`, except two wired the older way in
// runGallery(): ListView (no such convenience -- scroll position is a
// plain "scroll" event) and the removable Chips (share one "profile-tags"
// target via setRemoveTarget() rather than each reporting its own id).
//
// buildGalleryUi() runs fresh on every render, so every handler
// re-registers each time -- harmless, since it just replaces the handler
// with an identical one.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/style/Presets.h"
#include "lumina/style/Theme.h"
#include "lumina/widgets/Alert.h"
#include "lumina/widgets/Autocomplete.h"
#include "lumina/widgets/Avatar.h"
#include "lumina/widgets/Badge.h"
#include "lumina/widgets/Breadcrumb.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Calendar.h"
#include "lumina/widgets/Checkbox.h"
#include "lumina/widgets/Chart.h"
#include "lumina/widgets/Chip.h"
#include "lumina/widgets/ColorPicker.h"
#include "lumina/widgets/Combobox.h"
#include "lumina/widgets/DatePicker.h"
#include "lumina/widgets/Dialog.h"
#include "lumina/widgets/Divider.h"
#include "lumina/widgets/Expansion.h"
#include "lumina/widgets/FileUpload.h"
#include "lumina/widgets/Gauge.h"
#include "lumina/widgets/GlowButton.h"
#include "lumina/widgets/Image.h"
#include "lumina/widgets/Knob.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Link.h"
#include "lumina/widgets/ListView.h"
#include "lumina/widgets/LiveChart.h"
#include "lumina/widgets/LogPanel.h"
#include "lumina/widgets/Menu.h"
#include "lumina/widgets/NotificationCenter.h"
#include "lumina/widgets/NumberInput.h"
#include "lumina/widgets/Picker.h"
#include "lumina/widgets/ProgressBar.h"
#include "lumina/widgets/RadioGroup.h"
#include "lumina/widgets/Rating.h"
#include "lumina/widgets/Slider.h"
#include "lumina/widgets/SortableList.h"
#include "lumina/widgets/Spinner.h"
#include "lumina/widgets/Splitter.h"
#include "lumina/widgets/Stepper.h"
#include "lumina/widgets/Switch.h"
#include "lumina/widgets/Table.h"
#include "lumina/widgets/Tabs.h"
#include "lumina/widgets/TagInput.h"
#include "lumina/widgets/TextArea.h"
#include "lumina/widgets/TextInput.h"
#include "lumina/widgets/Timeline.h"
#include "lumina/widgets/TimePicker.h"
#include "lumina/widgets/Tooltip.h"
#include "lumina/widgets/Tree.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <iostream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace lumina::widgets;
using lumina::layouts::Card;
using lumina::layouts::CardProps;
using lumina::layouts::Column;
using lumina::layouts::ColumnProps;
using lumina::layouts::Row;
using lumina::layouts::RowProps;
using lumina::style::Align;
using lumina::style::Border;
using lumina::style::EdgeInsets;
using lumina::style::Style;

namespace {
    // All the misc UI state for this page's cards, bundled into one
    // struct driven by a single State<FormState>.
    struct FormState {
        std::string name;
        bool subscribed = false;
        bool notifications = true;
        double volume = 50.0;
        std::string plan = "basic";
        double age = 30.0;
        std::string bio;
        std::vector<std::string> tags = {"Design", "Engineering", "Growth"};
        bool dialogOpen = false;
        bool advancedExpanded = false;
        std::string activeTab = "tab1";
        bool actionsMenuOpen = false;
        std::string lastAction;
        // DatePicker/TimePicker/ColorPicker, each storing its native
        // <input> value format directly ("YYYY-MM-DD", "HH:MM",
        // "#rrggbb") rather than a parsed date/time/color type.
        std::string birthday = "2026-08-08";
        std::string alarmTime = "09:30";
        std::string accentColor = "#4c8dff";
        // Which of darkTheme/lightTheme (see runGallery() below) this
        // page currently renders with.
        std::string themeName = "dark";

        // Tree demo: expanded folders, checked files, last-clicked node.
        // "src" starts expanded so the tree isn't fully collapsed on
        // first load.
        std::set<std::string> treeExpandedIds = {"src"};
        std::set<std::string> treeCheckedIds;
        std::string treeSelectedId;

        // Stepper demo: current step id in its own 4-step flow.
        std::string stepperCurrentStepId = "account";

        // Timeline demo: the growing event feed plus a counter used to
        // pick the next synthetic deploy's text (see deployFor() below).
        // Seeded with one entry so the card isn't empty on first load.
        std::vector<lumina::widgets::Timeline::Entry> timelineEntries = {
            {.id = "e0", .title = "api deployed 2.2.0", .timestamp = "3 days ago",
             .description = "Initial rollout"},
        };
        std::uint64_t timelineDeployCount = 1;

        // Rating demo: click-to-set star value.
        int rating = 0;

        // Breadcrumb demo: current trail depth.
        int breadcrumbDepth = 1;

        // Calendar demo: displayed month plus any clicked date. The 0/0
        // defaults are never actually seen -- runGallery() overrides
        // both to the server's real current month when it builds the
        // initial FormState.
        int calendarYear = 0;
        int calendarMonth = 0;
        std::string calendarSelectedDate;

        // GlowButton demo: whether the pulse animation is on.
        bool glowPulsing = false;

        // Knob demo: click-and-drag rotary value.
        double knobValue = 50.0;

        // Autocomplete demo: live query plus whether the dropdown is
        // open (two fields, not one derived from the other).
        std::string searchQuery;
        bool searchShowSuggestions = false;

        // FileUpload demo: status line, updated once an upload completes
        // (see runGallery()'s server.onUpload() registration).
        std::string uploadStatus = "No file selected";

        // Splitter demo: split ratio, plus independent state for the
        // widget in each pane (click counter on the left, slider on the
        // right) so interacting there doesn't cross-talk with the
        // header's clickCount or the Profile card's volume.
        double splitterRatio = 0.5;
        int splitterClicks = 0;
        double splitterSliderValue = 50.0;

        // TagInput demo: committed tags plus the draft field's live text
        // -- a trailing comma commits the draft as a new tag, handled by
        // this file, not the widget.
        std::vector<std::string> tagInputTags = {"C++", "Rust"};
        std::string tagInputDraft;

        // SortableList demo: item order plus which slot a drag is
        // currently hovering over.
        std::vector<std::string> sortableItems = {"Design", "Build", "Test", "Ship"};
        std::optional<std::size_t> sortableDraggingIndex;
        std::optional<std::size_t> sortableDragOverIndex;

        // Alert demo: whether the dismissible warning is shown.
        bool alertVisible = true;

        // Combobox demo: committed value plus whether the dropdown is
        // open -- the value isn't required to be one of the options.
        std::string comboboxValue = "Basic";
        bool comboboxOpen = false;
    };

    // --- Tree demo data --------------------------------------------------
    Tree::Node makeFolder(std::string id, std::string label, const std::set<std::string>& expandedIds,
                           std::vector<Tree::Node> children) {
        const bool expanded = expandedIds.contains(id);
        return Tree::Node{.id = std::move(id), .label = std::move(label), .expanded = expanded,
                           .children = std::move(children)};
    }

    Tree::Node makeFile(std::string id, std::string label, const std::set<std::string>& checkedIds) {
        const bool checked = checkedIds.contains(id);
        return Tree::Node{.id = std::move(id), .label = std::move(label), .checked = checked};
    }

    std::vector<Tree::Node> buildFileTree(const std::set<std::string>& expandedIds,
                                           const std::set<std::string>& checkedIds) {
        std::vector<Tree::Node> roots;
        roots.push_back(makeFolder(
            "src", "src", expandedIds,
            {
                makeFolder("src/core", "core", expandedIds,
                           {
                               makeFile("src/core/VNode.h", "VNode.h", checkedIds),
                               makeFile("src/core/VNode.cpp", "VNode.cpp", checkedIds),
                           }),
                makeFolder("src/widgets", "widgets", expandedIds,
                           {
                               makeFile("src/widgets/Button.h", "Button.h", checkedIds),
                               makeFile("src/widgets/Button.cpp", "Button.cpp", checkedIds),
                           }),
            }));
        roots.push_back(makeFile("README.md", "README.md", checkedIds));
        return roots;
    }

    // --- Timeline demo data ------------------------------------------------
    struct SyntheticDeploy {
        const char* service;
        const char* version;
    };

    const SyntheticDeploy& deployFor(std::uint64_t count) {
        static const SyntheticDeploy pool[] = {
            {"api", "2.3.0"}, {"web", "1.14.2"}, {"worker", "0.9.1"}, {"api", "2.3.1"}, {"web", "1.15.0"},
        };
        constexpr std::size_t poolSize = sizeof(pool) / sizeof(pool[0]);
        return pool[count % poolSize];
    }

    // --- Breadcrumb demo data --------------------------------------------
    const std::string& breadcrumbFolderAt(std::size_t depth) {
        static const std::string pool[] = {"src", "widgets", "detail", "tests", "examples", "docs"};
        return pool[depth % (sizeof(pool) / sizeof(pool[0]))];
    }

    // --- Knob demo data ---------------------------------------------------
    // Same one-line split knob_example.cpp uses on its own -- Knob never
    // parses its own "x,y" drag payload (see Knob.h's own top comment),
    // so every consumer does this itself.
    std::pair<double, double> parseXY(const std::string& value) {
        const auto commaPos = value.find(',');
        return {std::stod(value.substr(0, commaPos)), std::stod(value.substr(commaPos + 1))};
    }

    // --- Autocomplete demo data --------------------------------------------
    // This catalog's own widget names double as the sample data -- fitting
    // for a widget gallery, and needs no separate "sample data" concept.
    // Same case-insensitive substring filter, capped at 6 results,
    // autocomplete_example.cpp uses on its own.
    std::vector<std::string> filterWidgetNames(const std::string& query) {
        static const std::vector<std::string> pool = {
            "Autocomplete", "Avatar", "Badge", "Breadcrumb", "Button", "Calendar", "Chart", "Checkbox",
            "Chip", "ColorPicker", "DatePicker", "Dialog", "Divider", "Expansion", "FileUpload", "Gauge",
            "GlowButton", "Image", "Knob", "Label", "Link", "ListView", "LiveChart", "LogPanel", "Menu",
            "NotificationCenter", "NumberInput", "Picker", "ProgressBar", "RadioGroup", "Rating", "Slider",
            "Spinner", "Stepper", "Switch", "Table", "Tabs", "TextArea", "TextInput", "Timeline",
            "TimePicker", "Tooltip", "Tree",
        };
        if (query.empty()) return {};
        auto toLower = [](std::string s) {
            std::ranges::transform(s, s.begin(), [](unsigned char c) { return std::tolower(c); });
            return s;
        };
        const std::string lowerQuery = toLower(query);
        std::vector<std::string> matches;
        for (const auto& word : pool) {
            if (toLower(word).find(lowerQuery) != std::string::npos) {
                matches.push_back(word);
                if (matches.size() >= 6) break;
            }
        }
        return matches;
    }

    // --- Calendar demo data -------------------------------------------
    // Same shape calendar_example.cpp uses on its own -- see that file
    // for the from-scratch reference this mirrors.
    std::string serverToday() {
        const auto days = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
        const std::chrono::year_month_day ymd{days};
        return std::format("{:04d}-{:02d}-{:02d}", static_cast<int>(ymd.year()),
                            static_cast<unsigned>(ymd.month()), static_cast<unsigned>(ymd.day()));
    }

    std::pair<int, int> parseYearMonth(const std::string& yearMonth) {
        return {std::stoi(yearMonth.substr(0, 4)), std::stoi(yearMonth.substr(5, 2))};
    }

    // --- Stepper demo data ---------------------------------------------
    std::vector<Stepper::Step> checkoutSteps() {
        return {{"account", "Account"}, {"shipping", "Shipping"}, {"payment", "Payment"}, {"review", "Review"}};
    }

    int stepIndexOf(const std::vector<Stepper::Step>& steps, const std::string& stepId) {
        for (std::size_t i = 0; i < steps.size(); ++i) {
            if (steps[i].id == stepId) return static_cast<int>(i);
        }
        return -1;
    }

    // --- LiveChart/LogPanel demo data -----------------------------------
    // Same deterministic generators live_chart_example.cpp/
    // live_log_example.cpp each use on their own -- see either file for
    // the from-scratch reference this mirrors.
    double syntheticSample(std::uint64_t tick, double phase, double amplitude, double midpoint) {
        const double jitter = static_cast<double>((tick * 2654435761ull) % 1000) / 1000.0 - 0.5;
        return midpoint + amplitude * std::sin(static_cast<double>(tick) * 0.18 + phase) + jitter * 6.0;
    }

    struct SyntheticLine {
        const char* text;
        LogPanel::Level level;
    };

    const SyntheticLine& lineFor(std::uint64_t tick) {
        static const SyntheticLine pool[] = {
            {"connection 7 opened (3 active)", LogPanel::Level::Info},
            {"GET /api/status 200 in 4ms", LogPanel::Level::Info},
            {"retrying upstream request (attempt 2/3)", LogPanel::Level::Warn},
            {"upstream request failed: connection reset", LogPanel::Level::Error},
            {"disk usage at 81% on /var/lib/lumina", LogPanel::Level::Warn},
        };
        constexpr std::size_t poolSize = sizeof(pool) / sizeof(pool[0]);
        return pool[tick % poolSize];
    }

    // A second Theme, picked by the "theme-picker" RadioGroup below --
    // proves theming is runtime-switchable, not a fixed set of colors read
    // once at startup. Tuned as its own palette rather than derived from
    // darkTheme, since a straight color inversion tends to look washed out.
    lumina::style::Theme makeLightTheme() {
        lumina::style::Theme t;
        t.background = lumina::style::Color::rgb(0xf4, 0xf3, 0xf0);
        t.surface = lumina::style::Color::rgb(0xff, 0xff, 0xff);
        t.text = lumina::style::Color::rgb(0x1a, 0x1c, 0x1a);
        t.textMuted = lumina::style::Color::rgb(0x5a, 0x60, 0x5c);
        t.borderColor = lumina::style::Color::rgb(0xd8, 0xd6, 0xd0);
        t.primary = lumina::style::Color::rgb(0xa8, 0x72, 0x1f);
        t.success = lumina::style::Color::rgb(0x2e, 0x7d, 0x32);
        t.warning = lumina::style::Color::rgb(0x8a, 0x6d, 0x1a);
        t.danger = lumina::style::Color::rgb(0xc6, 0x28, 0x28);
        t.info = lumina::style::Color::rgb(0x1a, 0x56, 0x8a);
        return t;
    }

    // Applies this gallery's shared themed-card look onto `style` IN
    // PLACE -- mutates three specific fields rather than replacing the
    // whole Style object, since Card's own constructor bakes in sensible
    // padding/cornerRadius/gap defaults a wholesale assignment would wipe
    // out (this shipped as a real bug once: every themed card rendered
    // with no padding at all).
    void applyPanelStyle(Style& style, const lumina::style::Theme& theme) {
        style.background = theme.surface;
        style.border = Border{1.0f, theme.borderColor};
        style.textColor = theme.text;
    }

    // Bundles everything a per-section buildXyz() function might need, so
    // each takes one parameter instead of a growing ad hoc list.
    // Constructed fresh in buildUi() every render, passed by const
    // reference for reading.
    //
    // Also safe to capture *by value* in a stored event-handler lambda:
    // every field except `form_`/`connections` is bound to an object with
    // the whole process's lifetime, so copying this struct just copies
    // references to those long-lived objects. `form_` (this render's own
    // snapshot) and `connections` are the two exceptions -- nothing below
    // reads either from inside a stored handler, only during this
    // render's own synchronous construction; handlers call
    // `.update()`/`.set()` on the long-lived State<T> instead.
    struct GalleryContext {
        const lumina::style::Theme& theme;
        const FormState& form_;
        lumina::core::State<FormState>& form;
        lumina::core::State<int>& clickCount;
        lumina::core::State<std::vector<std::string>>& items;
        int& nextItemId;
        lumina::core::State<float>& listScrollOffset;
        NotificationCenter& toasts;
        LiveChart& metrics;
        LogPanel& log;
        const std::vector<Stepper::Step>& stepperSteps;
        const std::string& today;
        const std::vector<lumina::net::ConnectionInfo>& connections;
    };

    // --- Theme card: dark/light switch ----------------------------------
    lumina::core::VNode buildThemeCard(const GalleryContext& ctx) {
        Card themeCard(CardProps{.id = "theme-card"}, [&] {
            Label("theme-label", "Theme").style().textColor = ctx.theme.textMuted;
            RadioGroup("theme-picker", {{"dark", "Dark"}, {"light", "Light"}}, ctx.form_.themeName)
                .onChange([ctx](const std::string& value) {
                    if (value != "dark" && value != "light") return;
                    // Pushed *before* form.update() -- see
                    // buildItemControlsRow()'s own "Add Item" handler for
                    // why that ordering (not the reverse) is what makes
                    // the toast show up on the very next render instead
                    // of the next unrelated one.
                    ctx.toasts.push("Switched to " + value + " theme.", NotificationCenter::Level::Info);
                    ctx.form.update([&value](FormState current) {
                        current.themeName = value;
                        return current;
                    });
                });
        });
        applyPanelStyle(themeCard.style(), ctx.theme);
        return themeCard.build();
    }

    // --- Header: click counter + mode picker ----------------------------
    lumina::core::VNode buildHeaderRow(const GalleryContext& ctx) {
        // Built before the Row below opens its own builder scope --
        // `incrementButton` is a real widget with an auto-registering
        // destructor, so declaring it inside the Row's own body (even in
        // a `{ }` block) would register the raw, unwrapped button as a
        // second child alongside the explicit registerWithCurrentParent()
        // call below.
        Button incrementButton("inc-btn", "Increment");
        incrementButton.style() = lumina::style::presets::control(ctx.theme);
        incrementButton.onClick([ctx](const std::string&) {
            ctx.clickCount.update([](int value) { return value + 1; });
        });
        lumina::core::VNode wrappedIncrement =
            Tooltip("inc-btn-tooltip", "Click to increment the counter").wrap(incrementButton.build());

        Row header(RowProps{.id = "header", .gap = 12}, [&] {
            Style countStyle;
            countStyle.fontSize = 28;
            countStyle.textColor = ctx.theme.text;
            Label("count", "Count: " + std::to_string(ctx.clickCount.get())).style() = countStyle;

            lumina::core::registerWithCurrentParent(std::move(wrappedIncrement));

            Picker("mode-picker", {{"a", "Mode A"}, {"b", "Mode B"}}, "a")
                // Nothing else on the page depends on the chosen mode --
                // this handler exists purely so Picker's own change event
                // has somewhere to go, matching every other widget on
                // this page.
                .onChange([](const std::string&) {})
                .style() = lumina::style::presets::control(ctx.theme);
        });
        header.style().alignItems = Align::Center;
        return header.build();
    }

    // --- GlowButton: a custom widget, built without touching Button.h ---
    // See GlowButton.h's own top comment -- a worked example proving
    // nothing about reporting a click back to the server is reserved for
    // this catalog's own widgets.
    lumina::core::VNode buildGlowButtonCard(const GalleryContext& ctx) {
        Card glowCard(CardProps{.id = "glow-card"}, [&] {
            Label("glow-label", "GlowButton (a custom widget, built without touching Button.h)")
                .style().textColor = ctx.theme.textMuted;
            GlowButton("glow-btn", ctx.form_.glowPulsing ? "Pulsing -- click to stop" : "Click to pulse")
                .setPulse(ctx.form_.glowPulsing)
                .onClick([ctx](const std::string&) {
                    ctx.form.update([](FormState current) {
                        current.glowPulsing = !current.glowPulsing;
                        return current;
                    });
                });
        });
        applyPanelStyle(glowCard.style(), ctx.theme);
        return glowCard.build();
    }

    // --- Item list: the only AddChildOp/RemoveChildOp demo --------------
    lumina::core::VNode buildItemControlsRow(const GalleryContext& ctx) {
        Row itemControls(RowProps{.id = "item-controls", .gap = 12}, [&] {
            Button("add-item-btn", "Add Item")
                .onClick([ctx](const std::string&) {
                    // Pushed before items.update(): update()'s own
                    // subscriber re-renders synchronously, so pushing
                    // first means the toast is already there for that
                    // render instead of only showing up on the next one.
                    ctx.toasts.push("Item added.", NotificationCenter::Level::Success);
                    ctx.items.update([&ctx](std::vector<std::string> current) {
                        current.push_back("Item " + std::to_string(ctx.nextItemId++));
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);
            Button("remove-item-btn", "Remove Item")
                .onClick([ctx](const std::string&) {
                    // No-op, not an error, on an empty list.
                    if (!ctx.items.get().empty()) {
                        ctx.toasts.push("Item removed.", NotificationCenter::Level::Warn);
                    }
                    ctx.items.update([](std::vector<std::string> current) {
                        if (!current.empty()) current.pop_back();
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);
        });
        return itemControls.build();
    }

    lumina::core::VNode buildItemListColumn(const GalleryContext& ctx) {
        Style itemStyle = lumina::style::presets::surface(ctx.theme);
        itemStyle.padding = EdgeInsets::symmetric(6, 12);
        Column itemList(ColumnProps{.id = "item-list", .gap = 6}, [&] {
            for (const auto& item : ctx.items.get()) {
                Label("item-" + item, item).style() = itemStyle;
            }
        });
        return itemList.build();
    }

    // --- Live connections table ------------------------------------------
    // A variable-length loop of addRow() calls needs a named local (not a
    // bare temporary) so it can accumulate rows across iterations before
    // being built -- see this file's own top comment on the same
    // reasoning for Tree/Timeline/Breadcrumb below.
    lumina::core::VNode buildConnectionsTable(const GalleryContext& ctx) {
        Table connectionsTable("connections", {"Connection ID"});
        connectionsTable.style() = lumina::style::presets::surface(ctx.theme);
        connectionsTable.style().padding = EdgeInsets::all(8);
        for (const auto& connection : ctx.connections) {
            connectionsTable.addRow(std::to_string(connection.id), {std::to_string(connection.id)});
        }
        return connectionsTable.build();
    }

    // --- Profile card -----------------------------------------------------
    lumina::core::VNode buildProfileCard(const GalleryContext& ctx) {
        Card formCard(CardProps{.id = "form-card"}, [&] {
            const std::string initials =
                ctx.form_.name.empty()
                    ? "?"
                    : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(ctx.form_.name[0]))));

            Row(RowProps{.id = "profile-header", .gap = 8}, [&] {
                Style avatarStyle;
                avatarStyle.background = ctx.theme.primary;
                avatarStyle.textColor = ctx.theme.background;
                Avatar("profile-avatar", initials, 32.0f).style() = avatarStyle;
                Label("name-label", "Name").style().textColor = ctx.theme.textMuted;
            }).style().alignItems = Align::Center;

            TextInput("name-input", ctx.form_.name, "Enter your name")
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.name = value;
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);

            Checkbox("subscribe-checkbox", "Subscribe to updates", ctx.form_.subscribed)
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.subscribed = (value == "true");
                        return current;
                    });
                });

            Switch("notifications-switch", "Notifications", ctx.form_.notifications)
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.notifications = (value == "true");
                        return current;
                    });
                });

            Label("volume-label", "Volume: " + std::to_string(static_cast<int>(ctx.form_.volume)))
                .style().textColor = ctx.theme.textMuted;
            Slider("volume-slider", 0, 100, ctx.form_.volume)
                .onChange([ctx](const std::string& value) {
                    try {
                        const double parsed = std::stod(value);
                        ctx.form.update([parsed](FormState current) {
                            current.volume = parsed;
                            return current;
                        });
                    } catch (const std::exception&) {
                        // Ignore malformed input rather than crash.
                    }
                });
            ProgressBar("volume-progress", ctx.form_.volume / 100.0).style().textColor = ctx.theme.primary;

            Style dividerStyle;
            dividerStyle.background = ctx.theme.borderColor;
            dividerStyle.margin = EdgeInsets::symmetric(4, 0);
            Divider("form-divider").style() = dividerStyle;

            RadioGroup(
                "plan-picker", {{"basic", "Basic"}, {"pro", "Pro"}, {"enterprise", "Enterprise"}}, ctx.form_.plan)
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.plan = value;
                        return current;
                    });
                });

            Row(RowProps{.id = "badge-row", .gap = 8}, [&] {
                Style badgeStyle;
                badgeStyle.background = ctx.form_.subscribed ? ctx.theme.primary : ctx.theme.borderColor;
                badgeStyle.textColor = ctx.theme.background;
                Badge("subscribed-badge", ctx.form_.subscribed ? "Subscribed" : "Not subscribed").style() =
                    badgeStyle;
                Spinner("loading-spinner", 16).style().textColor = ctx.theme.primary;
            }).style().alignItems = Align::Center;

            // Removable Chips: one shared target ("profile-tags") covers
            // however many tags exist. Each Chip is still a bare
            // temporary despite the loop -- nothing accumulates across
            // iterations here (unlike Tree/Timeline/Table), so no named
            // local is needed.
            Row(RowProps{.id = "tags-row", .gap = 6}, [&] {
                for (const auto& tag : ctx.form_.tags) {
                    Chip tagChip("tag-chip-" + tag, tag, /*removable=*/true);
                    tagChip.setRemoveTarget("profile-tags", tag);
                    applyPanelStyle(tagChip.style(), ctx.theme);
                }
            }).style().alignItems = Align::Center;

            Label("age-label", "Age: " + std::to_string(static_cast<int>(ctx.form_.age)))
                .style().textColor = ctx.theme.textMuted;
            NumberInput("age-input", ctx.form_.age, 0.0, 130.0, 1.0)
                .onChange([ctx](const std::string& value) {
                    try {
                        const double parsed = std::stod(value);
                        ctx.form.update([parsed](FormState current) {
                            current.age = parsed;
                            return current;
                        });
                    } catch (const std::exception&) {
                        // Ignore malformed input rather than crash.
                    }
                })
                .style() = lumina::style::presets::control(ctx.theme);

            // Pickers demo: DatePicker/TimePicker/ColorPicker side by
            // side, one Label summarizing all three current values --
            // see FormState::birthday/alarmTime/accentColor above for
            // why these are stored as their widgets' own native value
            // formats rather than a parsed date/time/color type.
            Label(
                "pickers-label", "Birthday: " + ctx.form_.birthday + "  ·  Alarm: " + ctx.form_.alarmTime +
                                     "  ·  Accent: " + ctx.form_.accentColor)
                .style().textColor = ctx.theme.textMuted;

            Row(RowProps{.id = "pickers-row", .gap = 8}, [&] {
                DatePicker("birthday-picker", ctx.form_.birthday)
                    .onChange([ctx](const std::string& value) {
                        ctx.form.update([&value](FormState current) {
                            current.birthday = value;
                            return current;
                        });
                    })
                    .style() = lumina::style::presets::control(ctx.theme);

                TimePicker("alarm-picker", ctx.form_.alarmTime)
                    .onChange([ctx](const std::string& value) {
                        ctx.form.update([&value](FormState current) {
                            current.alarmTime = value;
                            return current;
                        });
                    })
                    .style() = lumina::style::presets::control(ctx.theme);

                // No presets::control() here -- ColorPicker gets its own
                // default sizing from .lumina-colorpicker (see
                // www/index.html) that a text-field preset would only
                // fight with (padding meant for a text box, applied to a
                // small square swatch).
                ColorPicker("accent-picker", ctx.form_.accentColor)
                    .onChange([ctx](const std::string& value) {
                        ctx.form.update([&value](FormState current) {
                            current.accentColor = value;
                            return current;
                        });
                    });
            }).style().alignItems = Align::Center;

            Label("bio-label", "Bio (" + std::to_string(ctx.form_.bio.size()) + " characters)")
                .style().textColor = ctx.theme.textMuted;
            TextArea("bio-input", ctx.form_.bio, 3)
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.bio = value;
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);
        });
        applyPanelStyle(formCard.style(), ctx.theme);
        return formCard.build();
    }

    // --- Advanced card: Tabs, Expansion, Dialog trigger, Menu -----------
    lumina::core::VNode buildAdvancedCard(const GalleryContext& ctx) {
        Card advancedCard(CardProps{.id = "advanced-card"}, [&] {
            Tabs("info-tabs", ctx.form_.activeTab)
                .onClick([ctx](const std::string& value) {
                    if (value.empty()) return;
                    ctx.form.update([&value](FormState current) {
                        current.activeTab = value;
                        return current;
                    });
                })
                .addTab(
                    "tab1", "Overview",
                    lumina::core::VNode(
                        "tab1-content", "<div id=\"tab1-content\" style=\"padding-top:8px;\">"
                                         "State&lt;T&gt; on the server, a keyed VNode diff, patches over WebSocket."
                                         "</div>"))
                .addTab(
                    "tab2", "Settings",
                    lumina::core::VNode(
                        "tab2-content", "<div id=\"tab2-content\" style=\"padding-top:8px;\">"
                                         "The Profile card above is real server-side state -- refresh and it's "
                                         "still there.</div>"));

            Expansion("advanced-expansion", "What's actually happening here?", ctx.form_.advancedExpanded)
                .onClick([ctx](const std::string&) {
                    ctx.form.update([](FormState current) {
                        current.advancedExpanded = !current.advancedExpanded;
                        return current;
                    });
                })
                .setContent(lumina::core::VNode(
                    "advanced-body-text",
                    "<div id=\"advanced-body-text\" style=\"font-size:0.9rem;color:" + ctx.theme.textMuted.toCss() +
                        ";\">Every widget on this page is plain C++ describing a tree; the diff engine figures "
                        "out what changed between renders and sends only that.</div>"));

            Button("open-dialog-btn", "Show Info")
                .onClick([ctx](const std::string&) {
                    ctx.form.update([](FormState current) {
                        current.dialogOpen = true;
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);

            // Empty value: the trigger itself was clicked (toggle open).
            // Non-empty value: the clicked item's own id -- see Menu.h's
            // doc comment. Choosing an item always closes the menu
            // afterward.
            Menu("actions-menu", "Actions", ctx.form_.actionsMenuOpen)
                .onClick([ctx](const std::string& value) {
                    if (value.empty()) {
                        ctx.form.update([](FormState current) {
                            current.actionsMenuOpen = !current.actionsMenuOpen;
                            return current;
                        });
                        return;
                    }
                    if (value == "reset") ctx.clickCount.set(0);
                    ctx.form.update([&value](FormState current) {
                        current.lastAction = value == "reset" ? "Reset counter" : "Say hello";
                        current.actionsMenuOpen = false;
                        return current;
                    });
                })
                .addItem("reset", "Reset counter")
                .addItem("greet", "Say hello")
                .style() = lumina::style::presets::control(ctx.theme);

            Label("last-action-label", "Last menu action: " + (ctx.form_.lastAction.empty() ? "none" : ctx.form_.lastAction))
                .style().textColor = ctx.theme.textMuted;
        });
        applyPanelStyle(advancedCard.style(), ctx.theme);
        return advancedCard.build();
    }

    // --- Links row: Image + Link -----------------------------------------
    lumina::core::VNode buildLinksRow(const GalleryContext& ctx) {
        Row linksRow(RowProps{.id = "links-row", .gap = 12}, [&] {
            Image("logo-image", "https://picsum.photos/id/1025/64", "A placeholder logo image");
            Image("banner-image", "https://picsum.photos/id/1015/64", "A placeholder banner image");
            Link("docs-link", "Documentation", "https://example.com/docs").style().textColor = ctx.theme.primary;
            Link("about-link", "About", "https://example.com/about").style().textColor = ctx.theme.primary;
        });
        linksRow.style().alignItems = Align::Center;
        return linksRow.build();
    }

    // --- Charts: one dataset, two views -----------------------------------
    // Plain SVG generated server-side, fed from the same `items` State the
    // item list above uses, so adding/removing an item redraws both
    // charts through the ordinary diff/patch path. Series colors come
    // from `theme`, not Chart's own built-in palette, to show charts theme
    // like every other widget here.
    lumina::core::VNode buildChartCard(const GalleryContext& ctx) {
        Card chartCard(CardProps{.id = "chart-card"}, [&] {
            Label("chart-label", "Charts (SVG, rendered server-side)").style().textColor = ctx.theme.textMuted;

            std::vector<double> itemValues;
            std::vector<std::string> itemLabels;
            for (std::size_t i = 0; i < ctx.items.get().size(); ++i) {
                // Synthetic but deterministic per index -- this demo's
                // items carry no numeric payload of their own, and a
                // fixed formula keeps the chart stable across renders
                // instead of jittering on every unrelated re-render.
                itemValues.push_back(static_cast<double>(20 + (i * 29) % 70));
                itemLabels.push_back("#" + std::to_string(i + 1));
            }

            Chart("items-line-chart", Chart::Kind::Line, 440, 200)
                .setLabels(itemLabels)
                .addSeries({.name = "Items", .values = itemValues, .color = ctx.theme.primary});
            Chart("items-bar-chart", Chart::Kind::Bar, 440, 200)
                .setLabels(itemLabels)
                .addSeries({.name = "Items", .values = itemValues, .color = ctx.theme.success});
        });
        // Individual fields, not a wholesale `.style() = presets::surface(...)`
        // -- see applyPanelStyle()'s own doc comment for why that would
        // wipe Card's own baked-in padding/cornerRadius/gap defaults.
        chartCard.style().background = ctx.theme.surface;
        chartCard.style().border = Border{1.0f, ctx.theme.borderColor};
        return chartCard.build();
    }

    // --- Virtualized list: 200 rows, a handful of DOM nodes --------------
    lumina::core::VNode buildListCard(const GalleryContext& ctx) {
        Card listCard(CardProps{.id = "list-card"}, [&] {
            Label("big-list-label", "Virtualized list (200 rows)").style().textColor = ctx.theme.textMuted;

            constexpr int kListItemCount = 200;
            constexpr float kListRowHeight = 36.0f;
            constexpr float kListViewportHeight = 240.0f;
            Style listViewStyle;
            listViewStyle.border = Border{1.0f, ctx.theme.borderColor};
            listViewStyle.cornerRadius = 6;
            ListView("big-list", kListItemCount, kListRowHeight, kListViewportHeight)
                .setScrollOffset(ctx.listScrollOffset.get())
                .setItemBuilder([theme = ctx.theme](int index) {
                    const std::string rowId = "big-list-item-" + std::to_string(index);
                    std::string rowCss = "display:flex;align-items:center;height:100%;box-sizing:border-box;"
                                          "padding:0 12px;border-bottom:1px solid " +
                                          theme.borderColor.toCss() + ";color:" + theme.text.toCss() + ";";
                    if (index % 2 == 1) rowCss += "background-color:" + theme.surface.toCss() + ";";
                    return lumina::core::VNode(
                        rowId, "<div id=\"" + rowId + "\" style=\"" + lumina::core::escapeHtml(rowCss) +
                                   "\">Item #" + std::to_string(index) + "</div>");
                })
                .style() = listViewStyle;
        });
        // Same "individual fields, not wholesale" reasoning as
        // buildChartCard() above.
        listCard.style().background = ctx.theme.surface;
        listCard.style().border = Border{1.0f, ctx.theme.borderColor};
        return listCard.build();
    }

    // --- Tree: file browser ------------------------------------------------
    // Expand/select/check state all live in FormState (see its own doc
    // comments) -- Tree itself holds none of it, same "caller-supplied
    // data" shape Expansion's own `expanded` takes (see Tree.h's own top
    // comment). A variable-length loop of addNode() calls needs a named
    // local, same reasoning as the connections Table above.
    lumina::core::VNode buildTreeCard(const GalleryContext& ctx) {
        Card treeCard(CardProps{.id = "tree-card"}, [&] {
            Label("tree-label", "Tree (expand a folder, check a file, select one)").style().textColor =
                ctx.theme.textMuted;
            Label(
                "tree-status-label",
                "Selected: " + (ctx.form_.treeSelectedId.empty() ? std::string("(none)") : ctx.form_.treeSelectedId) +
                    " -- Checked: " + std::to_string(ctx.form_.treeCheckedIds.size()))
                .style().textColor = ctx.theme.textMuted;

            {
                Tree fileTree("gallery-tree");
                for (auto& rootNode : buildFileTree(ctx.form_.treeExpandedIds, ctx.form_.treeCheckedIds)) {
                    fileTree.addNode(std::move(rootNode));
                }
                fileTree.onToggle([ctx](const std::string& nodeId) {
                    ctx.form.update([&nodeId](FormState current) {
                        if (!current.treeExpandedIds.erase(nodeId)) current.treeExpandedIds.insert(nodeId);
                        return current;
                    });
                });
                fileTree.onSelect([ctx](const std::string& nodeId) {
                    ctx.form.update([&nodeId](FormState current) {
                        current.treeSelectedId = nodeId;
                        return current;
                    });
                });
                fileTree.onCheck([ctx](const std::string& nodeId) {
                    ctx.form.update([&nodeId](FormState current) {
                        if (!current.treeCheckedIds.erase(nodeId)) current.treeCheckedIds.insert(nodeId);
                        return current;
                    });
                });
            }
        });
        applyPanelStyle(treeCard.style(), ctx.theme);
        return treeCard.build();
    }

    // --- Stepper: checkout wizard ------------------------------------------
    // Step state is derived (see Stepper.h's own top comment), so only
    // the *current* step id lives in FormState -- same "caller owns the
    // data, widget just renders it" shape Tree above and every other
    // widget on this page already follows.
    lumina::core::VNode buildStepperCard(const GalleryContext& ctx) {
        Card stepperCard(CardProps{.id = "stepper-card"}, [&] {
            Label("stepper-label", "Stepper").style().textColor = ctx.theme.textMuted;

            Stepper("gallery-stepper", ctx.stepperSteps, ctx.form_.stepperCurrentStepId)
                .onClick([ctx](const std::string& stepId) {
                    ctx.form.update([&stepId](FormState current) {
                        current.stepperCurrentStepId = stepId;
                        return current;
                    });
                });

            const int stepIndex = stepIndexOf(ctx.stepperSteps, ctx.form_.stepperCurrentStepId);
            Row(RowProps{.id = "stepper-controls", .gap = 8}, [&] {
                Button("stepper-back-btn", "Back")
                    .onClick([ctx, stepIndex](const std::string&) {
                        if (stepIndex > 0) {
                            ctx.form.update([&ctx, stepIndex](FormState current) {
                                current.stepperCurrentStepId = ctx.stepperSteps[stepIndex - 1].id;
                                return current;
                            });
                        }
                    })
                    .style() = lumina::style::presets::control(ctx.theme);
                Button("stepper-next-btn", "Next")
                    .onClick([ctx, stepIndex](const std::string&) {
                        if (stepIndex >= 0 && stepIndex + 1 < static_cast<int>(ctx.stepperSteps.size())) {
                            ctx.form.update([&ctx, stepIndex](FormState current) {
                                current.stepperCurrentStepId = ctx.stepperSteps[stepIndex + 1].id;
                                return current;
                            });
                        }
                    })
                    .style() = lumina::style::presets::control(ctx.theme);
            });
        });
        applyPanelStyle(stepperCard.style(), ctx.theme);
        return stepperCard.build();
    }

    // --- Meters: Gauge + Rating --------------------------------------------
    // Gauge tracks the same `volume` value the Profile card's own
    // Slider/ProgressBar already track -- one dataset, another view, same
    // reasoning the Charts card above takes with `items`. Rating is
    // independent, its own click-to-set value.
    lumina::core::VNode buildMetersCard(const GalleryContext& ctx) {
        Card metersCard(CardProps{.id = "meters-card"}, [&] {
            Label("meters-label", "Meters (Gauge + Rating)").style().textColor = ctx.theme.textMuted;

            Row(RowProps{.id = "meters-row", .gap = 24}, [&] {
                Gauge("volume-gauge", ctx.form_.volume, 0.0, 100.0, 180.0f, 120.0f)
                    .setUnit("%")
                    .setZones({
                        {.upTo = 70.0, .color = ctx.theme.primary},
                        {.upTo = 100.0, .color = ctx.theme.danger},
                    });

                Column(ColumnProps{.id = "rating-column", .gap = 6}, [&] {
                    Label(
                        "rating-label",
                        ctx.form_.rating == 0 ? "Not rated yet" : "Rated: " + std::to_string(ctx.form_.rating) + "/5")
                        .style().textColor = ctx.theme.textMuted;
                    Rating("satisfaction-rating", ctx.form_.rating)
                        .onClick([ctx](const std::string& clicked) {
                            try {
                                const int parsed = std::stoi(clicked);
                                ctx.form.update([parsed](FormState current) {
                                    current.rating = parsed;
                                    return current;
                                });
                            } catch (const std::exception&) {
                                // Ignore malformed input rather than crash.
                            }
                        });
                });
            }).style().alignItems = Align::Center;
        });
        applyPanelStyle(metersCard.style(), ctx.theme);
        return metersCard.build();
    }

    // --- Knob: rotary input, the pointer-drag primitive's first widget ---
    // See Knob.h's own top comment and www/index.html's own doc comment
    // on data-lumina-drag. Wired to both "drag" (continuous, throttled
    // client-side) and "dragend" (the guaranteed-fresh final position) so
    // the committed value is always accurate at the end of a gesture, not
    // just approximately so -- same reasoning knob_example.cpp uses.
    lumina::core::VNode buildKnobCard(const GalleryContext& ctx) {
        Card knobCard(CardProps{.id = "knob-card"}, [&] {
            constexpr float kKnobSize = 100.0f;
            Label("knob-label", "Knob: " + std::to_string(static_cast<int>(ctx.form_.knobValue)))
                .style().textColor = ctx.theme.textMuted;

            auto handleDrag = [ctx](const std::string& payload) {
                const auto [x, y] = parseXY(payload);
                const double newValue = Knob::valueForPointerPosition(x, y, kKnobSize, kKnobSize, 0.0, 100.0);
                ctx.form.update([newValue](FormState current) {
                    current.knobValue = newValue;
                    return current;
                });
            };
            Knob("gallery-knob", ctx.form_.knobValue, 0.0, 100.0, kKnobSize, kKnobSize)
                .onDrag(handleDrag)
                .onDragEnd(handleDrag);
        });
        applyPanelStyle(knobCard.style(), ctx.theme);
        return knobCard.build();
    }

    // --- Splitter: draggable/resizable panes -----------------------------
    // A real interactive widget in each pane (Button+Label counter on the
    // left, Slider+Label on the right) proves panes hold actual widget
    // trees that keep working as the pane resizes. Own state
    // (splitterClicks/splitterSliderValue), not a reuse of the header's
    // clickCount/Profile card's volume, so interacting here doesn't
    // cross-talk with the rest of the page.
    constexpr float kGallerySplitterWidth = 420.0f;
    constexpr float kGallerySplitterHeight = 160.0f;

    lumina::core::VNode buildSplitterCounterPane(const GalleryContext& ctx) {
        Column pane("splitter-counter-pane");
        pane.style().gap = 8;
        pane.style().padding = EdgeInsets::all(12);
        pane.style().background = ctx.theme.surface;

        Label countLabel("splitter-count-label", "Clicks: " + std::to_string(ctx.form_.splitterClicks));
        Button incrementButton("splitter-increment-btn", "Click me");
        incrementButton.style() = lumina::style::presets::control(ctx.theme);
        incrementButton.onClick([ctx](const std::string&) {
            ctx.form.update([](FormState current) {
                current.splitterClicks++;
                return current;
            });
        });

        pane.addChild(countLabel.build());
        pane.addChild(incrementButton.build());
        return pane.build();
    }

    lumina::core::VNode buildSplitterSliderPane(const GalleryContext& ctx) {
        Column pane("splitter-slider-pane");
        pane.style().gap = 8;
        pane.style().padding = EdgeInsets::all(12);
        pane.style().background = ctx.theme.surface;

        Label valueLabel(
            "splitter-value-label", "Value: " + std::to_string(static_cast<int>(ctx.form_.splitterSliderValue)));
        Slider slider("splitter-value-slider", 0, 100, ctx.form_.splitterSliderValue);
        slider.onChange([ctx](const std::string& value) {
            try {
                const double parsed = std::stod(value);
                ctx.form.update([parsed](FormState current) {
                    current.splitterSliderValue = parsed;
                    return current;
                });
            } catch (const std::exception&) {
                // Ignore malformed input rather than crash.
            }
        });

        pane.addChild(valueLabel.build());
        pane.addChild(slider.build());
        return pane.build();
    }

    lumina::core::VNode buildSplitterCard(const GalleryContext& ctx) {
        // See this section's own top comment for why these are built
        // *before* the Card below opens its own builder scope.
        lumina::core::VNode firstPane = buildSplitterCounterPane(ctx);
        lumina::core::VNode secondPane = buildSplitterSliderPane(ctx);

        Card splitterCard(CardProps{.id = "splitter-card"}, [&] {
            Label("splitter-label", "Splitter (drag the divider)").style().textColor = ctx.theme.textMuted;

            Splitter splitter(
                "gallery-splitter", ctx.form_.splitterRatio, kGallerySplitterWidth, kGallerySplitterHeight);
            splitter.setFirstPane(std::move(firstPane));
            splitter.setSecondPane(std::move(secondPane));
            auto handleDrag = [ctx](const std::string& payload) {
                const auto commaPos = payload.find(',');
                const double x = std::stod(payload.substr(0, commaPos));
                const double newRatio = Splitter::ratioForPosition(x, kGallerySplitterWidth, 0.1, 0.9);
                ctx.form.update([newRatio](FormState current) {
                    current.splitterRatio = newRatio;
                    return current;
                });
            };
            splitter.onDrag(handleDrag);
            splitter.onDragEnd(handleDrag);
        });
        applyPanelStyle(splitterCard.style(), ctx.theme);
        return splitterCard.build();
    }

    // --- Breadcrumb: path trail --------------------------------------------
    // Same "Go deeper"/"Go to root" shape breadcrumb_example.cpp uses on
    // its own -- see that file for the from-scratch reference this
    // mirrors. addSegment()'s own loop count varies with
    // `form_.breadcrumbDepth`, so this needs a named local too, same
    // reasoning as Tree/Timeline/Table above.
    lumina::core::VNode buildBreadcrumbCard(const GalleryContext& ctx) {
        Card breadcrumbCard(CardProps{.id = "breadcrumb-card"}, [&] {
            Label("breadcrumb-label", std::to_string(ctx.form_.breadcrumbDepth + 1) + " segment(s)")
                .style().textColor = ctx.theme.textMuted;

            Row(RowProps{.id = "breadcrumb-controls", .gap = 8}, [&] {
                Button("breadcrumb-deeper-btn", "Go deeper")
                    .onClick([ctx](const std::string&) {
                        ctx.form.update([](FormState current) {
                            current.breadcrumbDepth++;
                            return current;
                        });
                    })
                    .style() = lumina::style::presets::control(ctx.theme);
                Button("breadcrumb-root-btn", "Go to root")
                    .onClick([ctx](const std::string&) {
                        ctx.form.update([](FormState current) {
                            current.breadcrumbDepth = 0;
                            return current;
                        });
                    })
                    .style() = lumina::style::presets::control(ctx.theme);
            });

            {
                Breadcrumb pathTrail("gallery-breadcrumb", /*maxVisible=*/4);
                pathTrail.addSegment({.id = "root", .label = "root"});
                for (int i = 0; i < ctx.form_.breadcrumbDepth; ++i) {
                    pathTrail.addSegment({.id = "seg" + std::to_string(i), .label = breadcrumbFolderAt(i)});
                }
                pathTrail.onClick([ctx](const std::string& segmentId) {
                    // Jump back to whichever segment was clicked: "root"
                    // resets to 0, "segN" truncates to depth N+1.
                    if (segmentId == "root") {
                        ctx.form.update([](FormState current) {
                            current.breadcrumbDepth = 0;
                            return current;
                        });
                    } else if (segmentId.starts_with("seg")) {
                        try {
                            const int depth = std::stoi(segmentId.substr(3)) + 1;
                            ctx.form.update([depth](FormState current) {
                                current.breadcrumbDepth = depth;
                                return current;
                            });
                        } catch (const std::exception&) {
                            // Ignore malformed input rather than crash.
                        }
                    }
                });
            }
        });
        applyPanelStyle(breadcrumbCard.style(), ctx.theme);
        return breadcrumbCard.build();
    }

    // --- Calendar: month grid ------------------------------------------------
    lumina::core::VNode buildCalendarCard(const GalleryContext& ctx) {
        Card calendarCard(CardProps{.id = "calendar-card"}, [&] {
            Label(
                "calendar-label",
                ctx.form_.calendarSelectedDate.empty() ? "No date selected"
                                                        : "Selected: " + ctx.form_.calendarSelectedDate)
                .style().textColor = ctx.theme.textMuted;

            Calendar("gallery-calendar", ctx.form_.calendarYear, ctx.form_.calendarMonth)
                .setToday(ctx.today)
                .setSelectedDate(ctx.form_.calendarSelectedDate)
                .setEventDates({ctx.today}) // "today" doubles as a sample event marker
                .onSelect([ctx](const std::string& iso) {
                    ctx.form.update([&iso](FormState current) {
                        current.calendarSelectedDate = iso;
                        return current;
                    });
                })
                .onNavigate([ctx](const std::string& yearMonth) {
                    const auto [newYear, newMonth] = parseYearMonth(yearMonth);
                    ctx.form.update([newYear, newMonth](FormState current) {
                        current.calendarYear = newYear;
                        current.calendarMonth = newMonth;
                        return current;
                    });
                });
        });
        applyPanelStyle(calendarCard.style(), ctx.theme);
        return calendarCard.build();
    }

    // --- Autocomplete: the live `input` event primitive's first widget ---
    // See Autocomplete.h's own top comment and TextInput.h's own doc
    // comment on why "change" stays this catalog's default everywhere
    // else. Owns no filtering logic of its own -- filterWidgetNames()
    // above is this file's own job, same "caller-supplied data" stance
    // Tree/Timeline take.
    lumina::core::VNode buildAutocompleteCard(const GalleryContext& ctx) {
        Card searchCard(CardProps{.id = "search-card"}, [&] {
            Label(
                "search-label",
                ctx.form_.searchQuery.empty() ? "Search widget names..." : "Query: " + ctx.form_.searchQuery)
                .style().textColor = ctx.theme.textMuted;

            Autocomplete("gallery-search", ctx.form_.searchQuery, "Search widget names...")
                .setSuggestions(
                    ctx.form_.searchShowSuggestions ? filterWidgetNames(ctx.form_.searchQuery)
                                                     : std::vector<std::string>{})
                .onInput([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.searchQuery = value;
                        current.searchShowSuggestions = !value.empty();
                        return current;
                    });
                })
                .onSelect([ctx](const std::string& chosen) {
                    ctx.form.update([&chosen](FormState current) {
                        current.searchQuery = chosen;
                        current.searchShowSuggestions = false;
                        return current;
                    });
                });
        });
        applyPanelStyle(searchCard.style(), ctx.theme);
        return searchCard.build();
    }

    // --- TagInput: the live `input` event primitive's second widget --------
    // Comma commits the draft as a new tag, entirely this file's own
    // onInput() handler doing that -- see TagInput.h's own top comment
    // for why, and for the client-side data-lumina-clear-on primitive
    // this widget needed that Autocomplete never did.
    lumina::core::VNode buildTagInputCard(const GalleryContext& ctx) {
        Card tagCard(CardProps{.id = "taginput-card"}, [&] {
            Label("taginput-label", std::format("{} tag(s)", ctx.form_.tagInputTags.size()))
                .style().textColor = ctx.theme.textMuted;

            TagInput("gallery-tags", ctx.form_.tagInputTags, ctx.form_.tagInputDraft, "Add a skill, then a comma...")
                .onInput([ctx](const std::string& value) {
                    if (!value.empty() && value.back() == ',') {
                        std::string tag = value.substr(0, value.size() - 1);
                        while (!tag.empty() && tag.front() == ' ') tag.erase(tag.begin());
                        while (!tag.empty() && tag.back() == ' ') tag.pop_back();
                        ctx.form.update([&tag](FormState current) {
                            if (!tag.empty()) current.tagInputTags.push_back(tag);
                            current.tagInputDraft.clear();
                            return current;
                        });
                    } else {
                        ctx.form.update([&value](FormState current) {
                            current.tagInputDraft = value;
                            return current;
                        });
                    }
                })
                .onRemoveTag([ctx](const std::string& tag) {
                    ctx.form.update([&tag](FormState current) {
                        std::erase(current.tagInputTags, tag);
                        return current;
                    });
                });
        });
        applyPanelStyle(tagCard.style(), ctx.theme);
        return tagCard.build();
    }

    // --- SortableList: the pointer-drag primitive's second widget -----------
    // See SortableList.h's own top comment for why each item gets its own
    // drag target instead of sharing one, and sortablelist_example.cpp's
    // own handleDrag() for why onItemDrag() is guarded on
    // sortableDraggingIndex still being set -- a real bug this shipped
    // with once already (a throttled "drag" arriving after an unthrottled
    // "dragend" that already cleared this exact state resurrected a
    // stale highlight).
    constexpr float kGallerySortableItemHeight = 40.0f;

    lumina::core::VNode buildSortableListCard(const GalleryContext& ctx) {
        Card sortableCard(CardProps{.id = "sortablelist-card"}, [&] {
            std::ostringstream order;
            order << "Order: ";
            for (std::size_t i = 0; i < ctx.form_.sortableItems.size(); ++i) {
                if (i > 0) order << " -> ";
                order << ctx.form_.sortableItems[i];
            }
            Label("sortablelist-label", order.str()).style().textColor = ctx.theme.textMuted;

            SortableList list("gallery-sortable", ctx.form_.sortableItems, kGallerySortableItemHeight);
            list.setDragOverIndex(ctx.form_.sortableDragOverIndex);
            list.onItemDragStart([ctx](std::size_t index, const std::string&) {
                ctx.form.update([index](FormState current) {
                    current.sortableDraggingIndex = index;
                    return current;
                });
            });
            list.onItemDrag([ctx](std::size_t, const std::string& value) {
                const auto commaPos = value.find(',');
                const double y = std::stod(value.substr(commaPos + 1));
                ctx.form.update([y](FormState current) {
                    if (!current.sortableDraggingIndex.has_value()) return current;
                    current.sortableDragOverIndex =
                        SortableList::indexForPosition(y, kGallerySortableItemHeight, current.sortableItems.size());
                    return current;
                });
            });
            list.onItemDragEnd([ctx](std::size_t, const std::string& value) {
                const auto commaPos = value.find(',');
                const double y = std::stod(value.substr(commaPos + 1));
                ctx.form.update([y](FormState current) {
                    const std::size_t target =
                        SortableList::indexForPosition(y, kGallerySortableItemHeight, current.sortableItems.size());
                    if (current.sortableDraggingIndex.has_value() && *current.sortableDraggingIndex != target) {
                        const std::string moved = current.sortableItems[*current.sortableDraggingIndex];
                        current.sortableItems.erase(
                            current.sortableItems.begin() + static_cast<long>(*current.sortableDraggingIndex));
                        current.sortableItems.insert(current.sortableItems.begin() + static_cast<long>(target), moved);
                    }
                    current.sortableDraggingIndex.reset();
                    current.sortableDragOverIndex.reset();
                    return current;
                });
            });
        });
        applyPanelStyle(sortableCard.style(), ctx.theme);
        return sortableCard.build();
    }

    // --- Alert: a persistent, dismissible contextual message ----------------
    // Deliberately not NotificationCenter -- see Alert.h's own top
    // comment. The Button is declared *before* the conditional Alert
    // (not after, the way it visually reads) for the same DOM-append
    // reasoning alert_example.cpp's own top comment explains: a removed-
    // then-re-added child always comes back at the end of its parent's
    // children, so putting the Alert last is what keeps a dismiss/reshow
    // cycle from visibly reordering it past the Button.
    lumina::core::VNode buildAlertCard(const GalleryContext& ctx) {
        Card alertCard(CardProps{.id = "alert-card"}, [&] {
            Label("alert-status-label", ctx.form_.alertVisible ? "Alert is showing" : "Alert dismissed")
                .style().textColor = ctx.theme.textMuted;

            Button("alert-reset-btn", "Show alert again").onClick([ctx](const std::string&) {
                ctx.form.update([](FormState current) {
                    current.alertVisible = true;
                    return current;
                });
            });

            if (ctx.form_.alertVisible) {
                Alert("gallery-alert", "3 unsaved changes will be lost if you navigate away.", Alert::Level::Warn,
                      true)
                    .onDismiss([ctx](const std::string&) {
                        ctx.form.update([](FormState current) {
                            current.alertVisible = false;
                            return current;
                        });
                    });
            }
        });
        applyPanelStyle(alertCard.style(), ctx.theme);
        return alertCard.build();
    }

    // --- Combobox: TextInput + Menu, not Autocomplete -----------------------
    // See Combobox.h's own top comment for the distinction from
    // Autocomplete above -- unfiltered fixed options behind a chevron
    // toggle, plus a field that accepts free text the option list never
    // constrains.
    std::vector<std::string> galleryPlans() {
        return {"Basic", "Pro", "Enterprise"};
    }

    lumina::core::VNode buildComboboxCard(const GalleryContext& ctx) {
        Card comboCard(CardProps{.id = "combobox-card"}, [&] {
            Label("combobox-label", "Plan: " + ctx.form_.comboboxValue).style().textColor = ctx.theme.textMuted;

            Combobox("gallery-combobox", galleryPlans(), ctx.form_.comboboxValue, ctx.form_.comboboxOpen,
                      "Choose a plan...")
                .onChange([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        current.comboboxValue = value;
                        return current;
                    });
                })
                .onMenuClick([ctx](const std::string& value) {
                    ctx.form.update([&value](FormState current) {
                        if (value.empty()) {
                            current.comboboxOpen = !current.comboboxOpen;
                        } else {
                            current.comboboxValue = value;
                            current.comboboxOpen = false;
                        }
                        return current;
                    });
                });
        });
        applyPanelStyle(comboCard.style(), ctx.theme);
        return comboCard.build();
    }

    // --- Timeline: deploy activity feed -------------------------------------
    // addEntry()'s own loop count grows with `form_.timelineEntries`, so
    // this needs a named local too, same reasoning as Tree/Table/
    // Breadcrumb above.
    lumina::core::VNode buildTimelineCard(const GalleryContext& ctx) {
        Card timelineCard(CardProps{.id = "timeline-card"}, [&] {
            Label("timeline-label", "Timeline").style().textColor = ctx.theme.textMuted;
            Button("add-deploy-btn", "Add Deploy Event")
                .onClick([ctx](const std::string&) {
                    ctx.form.update([](FormState current) {
                        const auto& deploy = deployFor(current.timelineDeployCount);
                        current.timelineEntries.push_back(Timeline::Entry{
                            .id = std::format("e{}", current.timelineDeployCount),
                            .title = std::format("{} deployed {}", deploy.service, deploy.version),
                            .timestamp = "just now",
                        });
                        current.timelineDeployCount++;
                        return current;
                    });
                })
                .style() = lumina::style::presets::control(ctx.theme);

            {
                Timeline deployTimeline("gallery-timeline");
                for (std::size_t i = 0; i < ctx.form_.timelineEntries.size(); ++i) {
                    Timeline::Entry entry = ctx.form_.timelineEntries[i];
                    if (!entry.color) {
                        // Alternates theme colors so this card visibly
                        // themes too -- same "pass an explicit color
                        // instead of the built-in palette" choice the
                        // Charts card above makes.
                        entry.color = i % 2 == 0 ? ctx.theme.primary : ctx.theme.success;
                    }
                    deployTimeline.addEntry(std::move(entry));
                }
            }
        });
        applyPanelStyle(timelineCard.style(), ctx.theme);
        return timelineCard.build();
    }

    // Scratch directory Server::onUpload() streams into below, cleaned up
    // by the completion handler itself the moment each upload finishes --
    // see buildFileUploadCard()'s own doc comment for why.
    constexpr std::string_view kGalleryUploadScratchDir = "gallery_uploads_scratch";

    // --- FileUpload: the HTTP upload primitive's only widget on this page --
    // Reports through a real HTTP POST, not the WebSocket pipeline. Purely
    // a display widget; the actual bytes are wired via server.onUpload()
    // in runGallery(). Server::onUpload() streams every chunk to disk as
    // it arrives, so unlike fileupload_example.cpp's own standalone demo,
    // this one deletes the file from its scratch directory the moment the
    // completion handler fires -- nothing lingers, just updates the status
    // line.
    lumina::core::VNode buildFileUploadCard(const GalleryContext& ctx) {
        Card uploadCard(CardProps{.id = "upload-card"}, [&] {
            Label("upload-label", "Pick a file to upload:").style().textColor = ctx.theme.textMuted;
            FileUpload("gallery-upload", ctx.form_.uploadStatus);
        });
        applyPanelStyle(uploadCard.style(), ctx.theme);
        return uploadCard.build();
    }

    // --- LiveChart/LogPanel: timer-driven, not click-driven -----------------
    // The one place on this page where State<T> isn't the whole story --
    // see GalleryContext's own doc comment for why `metrics`/`log`
    // specifically need to be long-lived objects, and the
    // server.runEvery() calls in runGallery() for what actually drives
    // them.
    lumina::core::VNode buildMetricsCard(const GalleryContext& ctx) {
        Card metricsCard(CardProps{.id = "metrics-card"}, [&] {
            Label("metrics-label", "LiveChart (streaming via Server::runEvery())").style().textColor =
                ctx.theme.textMuted;
            ctx.metrics.style().border = Border{1.0f, ctx.theme.borderColor};
            lumina::core::registerWithCurrentParent(ctx.metrics.build());
        });
        applyPanelStyle(metricsCard.style(), ctx.theme);
        return metricsCard.build();
    }

    lumina::core::VNode buildLogCard(const GalleryContext& ctx) {
        Card logCard(CardProps{.id = "log-card"}, [&] {
            Label("log-label", "LogPanel (streaming via Server::runEvery())").style().textColor = ctx.theme.textMuted;
            ctx.log.style().border = Border{1.0f, ctx.theme.borderColor};
            lumina::core::registerWithCurrentParent(ctx.log.build());
        });
        applyPanelStyle(logCard.style(), ctx.theme);
        return logCard.build();
    }

    // --- Dialog: only present in the tree at all while open -----------------
    // See its own onClick() below for the close path. Not wrapped in a
    // Card -- being position:fixed, its DOM position relative to
    // everything else is irrelevant.
    lumina::core::VNode buildDialog(const GalleryContext& ctx) {
        Dialog infoDialog("info-dialog", "About Lumina");
        // The dialog's own built-in close control reports a click on the
        // dialog's own id.
        infoDialog.onClick([ctx](const std::string&) {
            ctx.form.update([](FormState current) {
                current.dialogOpen = false;
                return current;
            });
        });
        infoDialog.setContent(lumina::core::VNode(
            "dialog-body",
            "<p id=\"dialog-body\">A reactive C++23 web UI framework -- this whole page is server "
            "state, diffed and patched over a WebSocket.</p>"));
        applyPanelStyle(infoDialog.style(), ctx.theme);
        return infoDialog.build();
    }

    // --- Assemble: the one function that calls every buildXyz() above -----
    // Deliberately plain `.addChild()`, not its own DSL body: every
    // buildXyz() above relies on there being no active builder scope
    // while it runs, so its own destructor-based auto-registration stays
    // a safe no-op. Opening a DSL scope here would break that for every
    // section at once.
    lumina::core::VNode buildGalleryUi(const GalleryContext& ctx) {
        Column appRoot("app-root");
        appRoot.addChild(buildThemeCard(ctx));
        appRoot.addChild(buildHeaderRow(ctx));
        appRoot.addChild(buildGlowButtonCard(ctx));
        appRoot.addChild(buildItemControlsRow(ctx));
        appRoot.addChild(buildItemListColumn(ctx));
        appRoot.addChild(buildConnectionsTable(ctx));
        appRoot.addChild(buildProfileCard(ctx));
        appRoot.addChild(buildAdvancedCard(ctx));
        appRoot.addChild(buildLinksRow(ctx));
        appRoot.addChild(buildChartCard(ctx));
        appRoot.addChild(buildListCard(ctx));
        appRoot.addChild(buildTreeCard(ctx));
        appRoot.addChild(buildStepperCard(ctx));
        appRoot.addChild(buildMetersCard(ctx));
        appRoot.addChild(buildKnobCard(ctx));
        appRoot.addChild(buildSplitterCard(ctx));
        appRoot.addChild(buildBreadcrumbCard(ctx));
        appRoot.addChild(buildCalendarCard(ctx));
        appRoot.addChild(buildAutocompleteCard(ctx));
        appRoot.addChild(buildTagInputCard(ctx));
        appRoot.addChild(buildSortableListCard(ctx));
        appRoot.addChild(buildAlertCard(ctx));
        appRoot.addChild(buildComboboxCard(ctx));
        appRoot.addChild(buildTimelineCard(ctx));
        appRoot.addChild(buildFileUploadCard(ctx));
        appRoot.addChild(buildMetricsCard(ctx));
        appRoot.addChild(buildLogCard(ctx));

        // NotificationCenter: like Dialog below, added directly rather
        // than wrapped in a Card -- it's already its own position:fixed
        // overlay (see NotificationCenter.h's own doc comment). Always
        // present (not conditional the way Dialog is) since it renders
        // nothing visible once `toasts` is empty.
        appRoot.addChild(ctx.toasts.build());

        if (ctx.form_.dialogOpen) {
            appRoot.addChild(buildDialog(ctx));
        }

        appRoot.style().gap = 16;
        appRoot.style().alignItems = Align::Stretch;
        appRoot.style().background = ctx.theme.background;
        appRoot.style().textColor = ctx.theme.text;
        appRoot.style().padding = EdgeInsets::all(24);
        appRoot.style().cornerRadius = 12;
        return appRoot.build();
    }

    // --- Server start: owns all state, builds nothing itself ---------------
    // The only function in this file that loads config, owns State<T>/
    // long-lived widgets, constructs the Server, and runs it. Every
    // widget is built by buildGalleryUi() (and the buildXyz() functions
    // it calls) instead -- this function's own buildUi lambda is just a
    // few lines assembling one GalleryContext per render and handing it
    // off.
    int runGallery(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);
        const lumina::style::Theme darkTheme;
        const lumina::style::Theme lightTheme = makeLightTheme();
        auto pickTheme = [&](const std::string& name) -> const lumina::style::Theme& {
            return name == "light" ? lightTheme : darkTheme;
        };

        lumina::core::State<int> clickCount(0);
        lumina::core::State<std::vector<std::string>> items(std::vector<std::string>{});

        // Calendar starts on the server's own current month -- see
        // FormState::calendarYear/calendarMonth's own doc comment for why
        // that's computed here rather than defaulted in the struct.
        const std::string today = serverToday();
        const auto [todayYear, todayMonth] = parseYearMonth(today.substr(0, 7));
        FormState initialForm;
        initialForm.calendarYear = todayYear;
        initialForm.calendarMonth = todayMonth;
        lumina::core::State<FormState> form(std::move(initialForm));

        lumina::core::State<float> listScrollOffset(0.0f);
        int nextItemId = 1;

        // LiveChart/LogPanel/NotificationCenter -- unlike every other
        // widget in this file, these three are long-lived objects
        // mutated in place across renders (push()/sweep()), not rebuilt
        // fresh from a State<T> snapshot each time -- see LiveChart.h's/
        // LogPanel.h's/NotificationCenter.h's own doc comments for why.
        LiveChart metrics("gallery-metrics-chart", LiveChart::Kind::Line, /*capacity=*/30, 420, 200);
        metrics.addSeries({.name = "CPU %"});
        metrics.addSeries({.name = "Mem %"});
        LogPanel log("gallery-log", /*capacity=*/150, 16.0f, 160.0f);
        NotificationCenter toasts("gallery-toasts");
        std::uint64_t liveTick = 0;

        const auto stepperSteps = checkoutSteps();

        // buildUi takes the current connections snapshot as a parameter
        // rather than reading server.connections() itself, because the
        // very first call below (building the static page baked into
        // Server's constructor) happens *before* that Server exists --
        // there is nothing to call .connections() on yet. Every call
        // after that first one is made through server.renderOn() further
        // down, which supplies the real, current snapshot.
        auto buildUi = [&](const std::vector<lumina::net::ConnectionInfo>& connectionsIn) {
            auto connections = connectionsIn;
            std::ranges::sort(connections, {}, &lumina::net::ConnectionInfo::id);
            const FormState& form_ = form.get();
            const lumina::style::Theme& theme = pickTheme(form_.themeName);

            GalleryContext ctx{
                .theme = theme,
                .form_ = form_,
                .form = form,
                .clickCount = clickCount,
                .items = items,
                .nextItemId = nextItemId,
                .listScrollOffset = listScrollOffset,
                .toasts = toasts,
                .metrics = metrics,
                .log = log,
                .stepperSteps = stepperSteps,
                .today = today,
                .connections = connections,
            };
            return buildGalleryUi(ctx);
        };

        lumina::net::Server<false> server(std::move(config), buildUi({}).getOutput());

        // Server::renderOn() (see its own doc comment in Server.hpp) folds
        // "re-render on every one of these States changing, and also on
        // every connection open/close" into one call -- equivalent to
        // subscribe()-ing individually to all four States below plus a
        // separate onConnectionsChanged(), which is what button_example.cpp
        // spells out by hand as the from-scratch reference for what this
        // convenience actually does under the hood. `buildUi` itself takes
        // a connections parameter (see its own comment above), so the
        // zero-argument build function renderOn() expects is a small
        // wrapper around it that supplies server.connections() each time.
        server.renderOn(
            [&] { return buildUi(server.connections()); }, clickCount, items, form, listScrollOffset);

        // Chip's remove buttons all report on the shared "profile-tags"
        // target (see the setRemoveTarget() call above) rather than any
        // one chip's own id, so -- like ListView's scroll below -- this is
        // registered directly against the EventRouter instead of at a
        // widget's own construction site.
        server.events().on("profile-tags", "click", [&form](const std::string& value) {
            if (value.empty()) return;
            form.update([&value](FormState current) {
                std::erase(current.tags, value);
                return current;
            });
        });

        // ListView has no .onChange()/.onClick() convenience -- its scroll
        // position is reported as a plain "scroll" event on its own id, so
        // it's wired the older way, directly against the EventRouter,
        // rather than at its own construction site above like every other
        // widget on this page. Debounced client-side (see
        // www/index.html's handleScrollEvent), so this fires at most
        // roughly every 80ms during continuous scrolling, not per pixel.
        server.events().on("big-list", "scroll", [&listScrollOffset](const std::string& value) {
            try {
                listScrollOffset.set(std::stof(value));
            } catch (const std::exception&) {
                // Ignore malformed input rather than crash.
            }
        });

        // FileUpload has no .onX() of its own -- the actual bytes arrive
        // through Server-level HTTP machinery (see Server::onUpload()),
        // same as profile-tags/big-list above. Deletes the scratch file
        // right after upload -- see buildFileUploadCard()'s comment.
        server.onUpload(
            "gallery-upload", kGalleryUploadScratchDir,
            [&form](const std::string& filename, std::uintmax_t sizeBytes) {
                form.update([&filename, sizeBytes](FormState current) {
                    current.uploadStatus = "Uploaded: " + filename + " (" + std::to_string(sizeBytes) + " bytes)";
                    return current;
                });
                std::error_code ec;
                std::filesystem::remove(std::filesystem::path(kGalleryUploadScratchDir) / filename, ec);
            });

        // LiveChart/LogPanel: the one part of this page driven by a timer
        // rather than user interaction, which is why `metrics`/`log` are
        // long-lived objects instead of State<T>-driven. One shared
        // runEvery() registration for both, just for convenience -- each
        // still gets its own background thread (see runEvery()'s doc).
        server.runEvery(std::chrono::milliseconds(700), [&] {
            ++liveTick;
            const double cpu = std::clamp(syntheticSample(liveTick, 0.0, 22.0, 45.0), 0.0, 100.0);
            const double mem = std::clamp(syntheticSample(liveTick, 1.7, 15.0, 60.0), 0.0, 100.0);
            metrics.push(std::format("t{}", liveTick), std::vector<double>{cpu, mem});

            const auto& line = lineFor(liveTick);
            log.push(line.text, line.level);

            server.renderAll([&] { return buildUi(server.connections()); });
        });

        // NotificationCenter: one shared, low-frequency sweep drives every
        // toast's expiry (see NotificationCenter.h). Only re-renders when
        // the sweep actually removed something.
        server.runEvery(std::chrono::milliseconds(500), [&] {
            const std::size_t before = toasts.size();
            toasts.sweep();
            if (toasts.size() != before) {
                server.renderAll([&] { return buildUi(server.connections()); });
            }
        });

        server.runWithSignalHandling();
        return 0;
    }
} // namespace

int main(int argc, char** argv) {
    try {
        return runGallery(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "fatal: " << error.what() << "\n";
        return 1;
    }
}
