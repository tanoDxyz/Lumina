// The widget gallery: every one of Lumina's widgets, wired to real
// server-side State<T>, in a single running app. Unlike every other file in
// examples/ (see examples/README.md), this one does NOT offer a
// `--style=dsl|explicit` choice -- it's not a side-by-side style
// comparison, it's the "kitchen sink" capstone that answers "what does a
// real page built from this catalog actually look like."
//
// Deliberately modular, not one giant render function: runGallery() at the
// bottom is the *only* thing that loads config, owns State<T>/long-lived
// widgets, constructs the Server, and runs it -- it never builds a single
// widget itself. Everything visible is built by a small buildXyz() function
// per section (buildThemeCard, buildProfileCard, ...), each taking one
// GalleryContext (see its own doc comment) and returning a plain
// lumina::core::VNode, with buildGalleryUi() as the one function that calls
// all of them and assembles the result. This keeps each section
// independently readable (and, if this ever grew test coverage, independently
// testable) instead of one 700-line lambda.
//
// Every buildXyz() function is free to use the Builder DSL (bare
// `Widget(...)` statements auto-attaching to their enclosing Row/Column/Card,
// see lumina/core/Builder.h) for its *own* children -- that's the style used
// throughout below, since it reads best once a tree gets this deep. But each
// function still builds its own top-level Card/Row as a *named* local and
// returns `.build()` explicitly, rather than letting it auto-register via
// its own destructor: buildGalleryUi() calls these functions from *outside*
// any active builder scope (it assembles their results the traditional
// `.addChild()` way, on purpose -- see its own doc comment), so there is
// nothing for that destructor to double-register into, the same
// double-registration hazard LiveChart-composing-Chart and
// LogPanel-composing-ListView already hit elsewhere in this catalog (see
// Chart.h's/ListView.h's own `detail::` doc comments). A handful of widgets
// that build up their contents in a variable-length loop (Tree, Timeline,
// Table, Breadcrumb) use a named local *inside* their own function too, each
// wrapped in its own small `{ }` scope positioned exactly where it should
// register within that function's own DSL body -- see the comments at each
// of those sites for why.
//
// Structure, top to bottom:
//   - A "Theme" Card: a RadioGroup switching the whole page between two
//     Theme instances (dark, the default, and light) -- every other
//     widget below reads its colors from whichever one is currently
//     active, so this is the one control that visibly restyles the
//     entire rest of the page, not just its own card.
//   - Header: a click counter (Button, wrapped in a Tooltip, plus Label)
//     and a mode Picker.
//   - A "GlowButton" Card: a custom widget built without touching
//     Button.h/Button.cpp at all (see GlowButton.h's own top comment) --
//     a click toggles its pulse animation.
//   - Item list: Buttons that add/remove Labels from a Column -- the one
//     part of this demo that actually exercises AddChildOp/RemoveChildOp,
//     since everything else here only ever changes an existing node's own
//     text/style/value, never the *shape* of the tree.
//   - A live connections Table.
//   - A "Profile" Card: Avatar, TextInput, Checkbox, Switch, Slider,
//     ProgressBar (tracking the same value as the slider), Divider,
//     RadioGroup, Badge, Spinner, removable Chips, NumberInput, a
//     DatePicker/TimePicker/ColorPicker row, and TextArea.
//   - An "Advanced" Card: Tabs, Expansion, a Dialog (opened via a Button;
//     see its own construction below for why it's only added to the tree
//     at all while open), and a Menu.
//   - A "Links" row: two Image widgets and two Link widgets.
//   - A "Charts" Card: a Line and a Bar Chart over the same dataset,
//     both plain SVG generated server-side (see Chart.h) and fed from
//     the same `items` State the item list above uses, so adding or
//     removing an item redraws them through the ordinary diff/patch
//     path -- there is nothing chart-specific in the client at all.
//   - A virtualized ListView over 200 rows.
//   - A "Tree" Card: a small file browser -- expand/collapse folders,
//     check files, select one -- all state living in FormState, same
//     "caller owns the data" shape every widget on this page already
//     follows (see Tree.h's own top comment).
//   - A "Stepper" Card: a 4-step checkout wizard with Back/Next buttons,
//     plus click-to-jump-back on any already-Done step.
//   - A "Meters" Card: a Gauge tracking the same volume value the Profile
//     card's own Slider/ProgressBar track, next to a click-to-set Rating.
//   - A "Knob" Card: a rotary input built on the pointer-drag primitive
//     (see Knob.h's own top comment and www/index.html's own doc comment
//     on data-lumina-drag) -- click and drag to set its value.
//   - A "Breadcrumb" Card: a growable path trail with "Go deeper"/"Go to
//     root" buttons, so its truncation past maxVisible actually kicks in.
//   - A "Calendar" Card: a month grid on the server's own current month,
//     with prev/next navigation and click-to-select.
//   - An "Autocomplete" Card: a live-filtered search over this catalog's
//     own widget names, built on the live `input` event primitive (see
//     Autocomplete.h's own top comment) rather than TextInput's "change".
//   - A "Timeline" Card: a deploy-activity feed that grows one click at a
//     time ("Add Deploy Event"), alternating theme colors per entry to
//     prove Timeline themes too (see Entry::color's own doc comment).
//   - A "FileUpload" Card: a native file picker reporting through a real
//     HTTP POST (see FileUpload.h's own top comment and
//     Server::onUpload()'s own doc comment) rather than the WebSocket
//     patch pipeline every other widget on this page uses.
//   - A "LiveChart" Card and a "LogPanel" Card: the one part of this page
//     driven by a timer instead of user interaction. `metrics`/`log` are
//     long-lived objects owned by runGallery() itself (see GalleryContext's
//     own doc comment), not rebuilt fresh from State<T> like everything
//     else on this page -- see LiveChart.h's/LogPanel.h's own doc comments
//     for why. Server::runEvery() (see its own doc comment in Server.hpp)
//     drives both from one shared 700ms tick.
//   - A NotificationCenter overlay (position:fixed, so it has no fixed
//     spot in this list): toasts pushed by real actions elsewhere on this
//     page (adding/removing an item, switching theme) rather than its own
//     dedicated demo buttons, auto-dismissed via a second
//     Server::runEvery() registration driving its shared sweep.
//
// Every interactive widget's handler is registered right at its own
// construction site via `.onClick()`/`.onChange()` (see
// lumina/core/EventBinding.h), not through a separate
// `server.events().on(id, eventName, ...)` call elsewhere in the file --
// with two deliberate exceptions, both wired the older way in
// runGallery() below: ListView has no `.onClick()`/`.onChange()`
// convenience at all (its scroll position is reported as a plain "scroll"
// event), and the removable Chips share one "profile-tags" target via
// setRemoveTarget() rather than each reporting on its own id, so the
// handler for it can't live on any one chip's own `.onClick()` -- see
// Chip.h's own doc comment on setRemoveTarget() for why.
//
// buildGalleryUi() runs fresh on every render (see State<T>'s own doc
// comment for why that's the model everywhere in Lumina), so every one of
// those `.onClick()`/`.onChange()` calls re-registers its handler every
// single render -- harmless, since re-registering the same (id, eventName)
// just replaces the handler with an identical one (see EventRouter::on()).
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/style/Presets.h"
#include "lumina/style/Theme.h"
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
#include "lumina/widgets/Spinner.h"
#include "lumina/widgets/Splitter.h"
#include "lumina/widgets/Stepper.h"
#include "lumina/widgets/Switch.h"
#include "lumina/widgets/Table.h"
#include "lumina/widgets/Tabs.h"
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
#include <cstdint>
#include <format>
#include <iostream>
#include <set>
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
    // Everything the "Profile" and "Advanced" cards hold, bundled into one
    // struct driven by one State<FormState> -- these fields genuinely
    // belong together as "misc demo UI state," the same reasoning
    // main.cpp's own retired demo used for the identical struct.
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
        // Pickers demo: DatePicker/TimePicker/ColorPicker, each storing
        // its native <input> value format directly (see each widget's own
        // header for why -- "YYYY-MM-DD", "HH:MM", "#rrggbb") rather than
        // a parsed C++ date/time/color type, same "misc demo UI state"
        // reasoning as themeName above.
        std::string birthday = "2026-08-08";
        std::string alarmTime = "09:30";
        std::string accentColor = "#4c8dff";
        // Which of darkTheme/lightTheme (see runGallery() below) this
        // page is currently rendered with -- part of FormState like
        // everything else here, not a separate State<std::string>, for
        // the same reason `plan`/`activeTab` are: it's one more piece of
        // "misc demo UI state" a render needs to read, not a field that
        // benefits from its own independent subscription.
        std::string themeName = "dark";

        // Tree demo: which folders are expanded, which files are
        // checked, and which node was last clicked -- same "misc demo UI
        // state" reasoning as everything else in this struct. "src"
        // starts expanded so the tree isn't fully collapsed on first
        // load.
        std::set<std::string> treeExpandedIds = {"src"};
        std::set<std::string> treeCheckedIds;
        std::string treeSelectedId;

        // Stepper demo: linear position in its own 4-step flow, entirely
        // independent of everything else on this page.
        std::string stepperCurrentStepId = "account";

        // Timeline demo: the growing event feed plus a counter used only
        // to pick the next synthetic deploy's text -- see deployFor()
        // below. Seeded with one entry so the card isn't empty on first
        // load.
        std::vector<lumina::widgets::Timeline::Entry> timelineEntries = {
            {.id = "e0", .title = "api deployed 2.2.0", .timestamp = "3 days ago",
             .description = "Initial rollout"},
        };
        std::uint64_t timelineDeployCount = 1;

        // Rating demo: a simple click-to-set star value, independent of
        // everything else on this page -- same "misc demo UI state"
        // reasoning as everything else in this struct.
        int rating = 0;

        // Breadcrumb demo: same "Go deeper"/"Go to root" shape
        // breadcrumb_example.cpp uses on its own -- see that file for the
        // from-scratch reference this mirrors.
        int breadcrumbDepth = 1;

        // Calendar demo: which month is displayed, plus any date the
        // visitor has clicked. The 0/0 defaults here are never actually
        // seen -- runGallery() overrides both to the server's real
        // current month in its own initial FormState construction below
        // (see Calendar.h's own doc comment on why this widget never
        // assumes "today" on its own).
        int calendarYear = 0;
        int calendarMonth = 0;
        std::string calendarSelectedDate;

        // GlowButton demo: whether the pulse animation is currently on --
        // same "misc demo UI state" reasoning as everything else here.
        bool glowPulsing = false;

        // Knob demo: a click-and-drag rotary value, independent of
        // everything else on this page.
        double knobValue = 50.0;

        // Autocomplete demo: the live query plus whether the dropdown
        // should be open -- same shape autocomplete_example.cpp uses on
        // its own (see its own SearchState for why these are two fields,
        // not one derived from the other).
        std::string searchQuery;
        bool searchShowSuggestions = false;

        // FileUpload demo: status line under the picker, updated once an
        // upload completes -- see runGallery()'s own server.onUpload()
        // registration.
        std::string uploadStatus = "No file selected";

        // Splitter demo: the split ratio, plus independent state for the
        // real widget living in each pane (a click counter on the left,
        // a slider on the right) -- own fields, not a reuse of the
        // header's own clickCount/the Profile card's own volume, so
        // clicking/dragging inside the splitter's own panes doesn't
        // cross-talk with unrelated parts of this page.
        double splitterRatio = 0.5;
        int splitterClicks = 0;
        double splitterSliderValue = 50.0;
    };

    // --- Tree demo data --------------------------------------------------
    // Same small file-tree shape tree_example.cpp uses on its own --
    // see that file for the from-scratch reference this mirrors.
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
    // Same small fixed pool timeline_example.cpp uses on its own -- see
    // that file for the from-scratch reference this mirrors.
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
    // Same fixed pool breadcrumb_example.cpp uses on its own -- see that
    // file for the from-scratch reference this mirrors.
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
    // proves theming is actually runtime-switchable, not just a fixed set
    // of colors read once at startup: the whole gallery tree rebuilds and
    // re-diffs against whichever of runGallery()'s two Theme instances
    // FormState::themeName currently names. Tuned as its own palette
    // rather than derived from darkTheme, since a straight color inversion
    // tends to produce washed-out, low-contrast results -- see each
    // field's value below for the light-mode-appropriate equivalent of
    // darkTheme's own semantic colors.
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

    // Applies this gallery's shared themed-card look (surface background,
    // border, primary text) onto `style` IN PLACE -- deliberately mutates
    // three specific fields rather than replacing the whole Style object
    // (`style() = someStyle`). That distinction matters here specifically
    // because Card's own constructor (see Card.cpp) bakes in sensible
    // padding/cornerRadius/gap defaults as a starting point -- a wholesale
    // assignment would silently wipe those out from under every card
    // using this helper, which is exactly what shipped here once already
    // (every themed card rendered with no padding at all, its contents
    // jammed together with no breathing room, until caught in the
    // browser). Mutating specific fields, the same way the original
    // explicit-style version of this file always did it, leaves whatever
    // else the widget already had alone.
    void applyPanelStyle(Style& style, const lumina::style::Theme& theme) {
        style.background = theme.surface;
        style.border = Border{1.0f, theme.borderColor};
        style.textColor = theme.text;
    }

    // Bundles everything a per-section buildXyz() function below might
    // need, so each one takes a single parameter instead of a long, ad
    // hoc list that grows every time a new section needs one more piece
    // of shared state. Constructed fresh in buildUi() on every render
    // (see runGallery()'s own buildUi lambda) and passed by const
    // reference into every buildXyz() function for reading.
    //
    // Also safe to capture *by value* in a stored event-handler lambda
    // (several buildXyz() functions below do exactly that --
    // `[ctx](const std::string& value) { ... }`), which is not generally
    // true of a struct built fresh per render: every field here except
    // `form_` and `connections` is bound to an object with the whole
    // server *process's* lifetime (`form`/`clickCount`/`items`/
    // `nextItemId`/`toasts`/`metrics`/`log`/`stepperSteps`/`today` are
    // all declared once in runGallery()'s own outer scope, never
    // per-render), so copying this struct just copies a handful of
    // references to those same long-lived objects -- cheap, and always
    // valid even from a handler invoked many renders later. `form_`
    // (this render's own `form.get()` snapshot) and `connections` (this
    // render's own connection list) are the two exceptions: nothing
    // below ever reads either one from inside a *stored* handler, only
    // during the synchronous construction that builds this render's own
    // tree -- every handler here calls `.update()`/`.set()` on a
    // long-lived State<T> instead, never a stale snapshot.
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
        // Built *before* the Row below opens its own builder scope, and
        // explicitly `.build()`-ed into a plain VNode here too -- not
        // because Tooltip needs that (see its own top comment: it has no
        // destructor-based auto-registration at all, it just wraps an
        // already-built VNode and hands back a new one), but because
        // `incrementButton` itself does, being a real widget like any
        // other. Declaring it inside the Row's own body lambda (even
        // wrapped in a `{ }` block) would still destroy it *while that
        // Row is active as the current builder scope*, so its own
        // destructor would register the raw, un-wrapped button as a
        // *second*, duplicate child alongside the explicit
        // registerWithCurrentParent() call below -- exactly the kind of
        // double-registration bug this file's own top comment warns
        // about elsewhere, just triggered by Tooltip's different shape
        // instead of a long-lived object. Building it out here instead
        // means its eventual destruction happens after the Row has
        // already finished being "current parent," making that
        // destructor's own registration attempt the safe no-op every
        // other buildXyz() function in this file already relies on.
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
                    // toasts.push() *before* items.update(): update()'s
                    // own State<T> subscriber re-renders synchronously
                    // (see renderOn() below), so whichever of these runs
                    // second is what the very next render actually
                    // reflects -- pushing first means the toast is
                    // already there by the time that render happens,
                    // instead of only showing up on whatever render (the
                    // next LiveChart/LogPanel tick, at most 700ms later)
                    // happens to come after it.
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
            // however many tags currently exist -- see
            // Chip::setRemoveTarget's own doc comment. Each Chip is still
            // a bare temporary despite the loop: nothing accumulates
            // across iterations here (unlike Tree/Timeline/Table), so
            // every iteration's Chip registers immediately at its own
            // statement's end, in correct loop order, with no named
            // local needed.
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
    // Plain SVG generated server-side, no client-side charting library --
    // see Chart.h's own doc comment for why. Fed from the same `items`
    // State the item list above uses, so adding/removing an item visibly
    // redraws both charts through the ordinary diff/patch path, with
    // nothing chart-specific anywhere in the client. Series colors come
    // from `theme` rather than Chart's own built-in palette, to show that
    // charts theme like every other widget here.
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
    // A real, ordinary interactive widget in each pane (a Button+Label
    // counter on the left, a Slider+Label on the right) -- proves panes
    // hold actual widget trees, not placeholder content, and that they
    // keep working live as the pane around them resizes. Own state
    // (splitterClicks/splitterSliderValue), not a reuse of the header's
    // own clickCount/the Profile card's own volume, so interacting here
    // doesn't cross-talk with unrelated parts of this page. See
    // splitter_example.cpp for the standalone, from-scratch reference
    // this mirrors -- including the same "build pane content *before*
    // opening the Card's own builder scope" precaution both
    // buildSplitterCounterPane()/buildSplitterSliderPane() need, for the
    // same reason.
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

    // --- FileUpload: the HTTP upload primitive's first (and only) widget --
    // See FileUpload.h's own top comment and Server::onUpload()'s own
    // doc comment -- the one widget on this page that reports through a
    // real HTTP POST rather than the WebSocket patch pipeline. Purely a
    // display widget (no .onX() of its own); the actual bytes are wired
    // via server.onUpload() in runGallery() below, not here. Unlike
    // fileupload_example.cpp's own standalone demo, this one doesn't
    // write the upload to disk -- just updates the status line -- to
    // avoid leaving stray files behind in whatever directory the gallery
    // happens to be run from.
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
    // Deliberately plain `.addChild()`, not its own DSL body -- every
    // buildXyz() function above builds its own top-level Card/Row as a
    // named local and returns `.build()` explicitly, relying on there
    // being *no* active builder scope while it does so (see this file's
    // own top comment for why: that's what keeps each one's own
    // destructor-based auto-registration a safe no-op instead of a
    // double registration). Opening a DSL scope here would break that
    // assumption for every single section at once.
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

        // FileUpload has no .onX() of its own -- receiving the actual
        // uploaded bytes needs Server-level HTTP machinery no widget's
        // own construction site reaches (see Server::onUpload()'s own
        // doc comment), same "wired the older way" reasoning as
        // profile-tags/big-list above. Unlike fileupload_example.cpp's
        // own standalone demo, this one doesn't write to disk -- see
        // buildFileUploadCard()'s own doc comment for why.
        server.onUpload("gallery-upload", [&form](const std::string& filename, std::string data) {
            form.update([&filename, &data](FormState current) {
                current.uploadStatus = "Uploaded: " + filename + " (" + std::to_string(data.size()) + " bytes)";
                return current;
            });
        });

        // LiveChart/LogPanel: the one part of this page driven by a timer
        // rather than user interaction -- see the `metrics`/`log`
        // declarations above for why they're long-lived objects instead
        // of State<T>-driven like everything else here. Sharing one
        // Server::runEvery() registration for both (rather than one each)
        // is just convenient given they want about the same cadence, not
        // something runEvery() requires -- see its own doc comment for
        // why each registration gets its own background thread regardless.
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
        // toast's expiry -- see NotificationCenter.h's own top comment for
        // why this beats a timer per toast. Only re-renders when the sweep
        // actually removed something, same as notification_example.cpp's
        // own standalone wiring.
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
