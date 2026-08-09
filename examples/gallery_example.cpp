// The widget gallery: every one of Lumina's 25 widgets, wired to real
// server-side State<T>, in a single running app. Unlike every other file in
// examples/ (see examples/README.md), this one does NOT offer a
// `--style=dsl|explicit` choice -- it's not a side-by-side style
// comparison, it's the "kitchen sink" capstone that answers "what does a
// real page built from this catalog actually look like." For a focused,
// two-styles-compared look at any *one* widget's own API, see that
// widget's own <name>_example.cpp instead; this file is built with the
// explicit `.build()`/`.addChild()` style throughout, the same style
// main.cpp's own (much larger) demo used before it was trimmed down to a
// bare Server run-flow -- see main.cpp's own doc comment.
//
// Structure, top to bottom:
//   - A "Theme" Card: a RadioGroup switching the whole page between two
//     Theme instances (dark, the default, and light) -- every other
//     widget below reads its colors from whichever one is currently
//     active, so this is the one control that visibly restyles the
//     entire rest of the page, not just its own card.
//   - Header: a click counter (Button, wrapped in a Tooltip, plus Label)
//     and a mode Picker.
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
// buildUi() runs fresh on every render (see State<T>'s own doc comment for
// why that's the model everywhere in Lumina), so every one of those
// `.onClick()`/`.onChange()` calls below re-registers its handler every
// single render -- harmless, since re-registering the same (id, eventName)
// just replaces the handler with an identical one (see EventRouter::on()).
// What would NOT be harmless is registering two *different* things against
// the same (id, eventName): the real logic lives here and only here, never
// duplicated via a second server.events().on() call for the same id
// elsewhere -- the second registration would silently win and the first
// would never fire again.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/core/State.h"
#include "lumina/layouts/Card.h"
#include "lumina/layouts/Column.h"
#include "lumina/layouts/Row.h"
#include "lumina/net/Server.hpp"
#include "lumina/style/Presets.h"
#include "lumina/style/Theme.h"
#include "lumina/widgets/Avatar.h"
#include "lumina/widgets/Badge.h"
#include "lumina/widgets/Button.h"
#include "lumina/widgets/Checkbox.h"
#include "lumina/widgets/Chart.h"
#include "lumina/widgets/Chip.h"
#include "lumina/widgets/ColorPicker.h"
#include "lumina/widgets/DatePicker.h"
#include "lumina/widgets/Dialog.h"
#include "lumina/widgets/Divider.h"
#include "lumina/widgets/Expansion.h"
#include "lumina/widgets/Image.h"
#include "lumina/widgets/Label.h"
#include "lumina/widgets/Link.h"
#include "lumina/widgets/ListView.h"
#include "lumina/widgets/Menu.h"
#include "lumina/widgets/NumberInput.h"
#include "lumina/widgets/Picker.h"
#include "lumina/widgets/ProgressBar.h"
#include "lumina/widgets/RadioGroup.h"
#include "lumina/widgets/Slider.h"
#include "lumina/widgets/Spinner.h"
#include "lumina/widgets/Switch.h"
#include "lumina/widgets/Table.h"
#include "lumina/widgets/Tabs.h"
#include "lumina/widgets/TextArea.h"
#include "lumina/widgets/TextInput.h"
#include "lumina/widgets/TimePicker.h"
#include "lumina/widgets/Tooltip.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

using namespace lumina::widgets;
using lumina::layouts::Card;
using lumina::layouts::Column;
using lumina::layouts::Row;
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
    };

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

    int runGallery(int argc, char** argv) {
        auto config = lumina::config::ConfigLoader::load(argc, argv);
        const lumina::style::Theme darkTheme;
        const lumina::style::Theme lightTheme = makeLightTheme();
        auto pickTheme = [&](const std::string& name) -> const lumina::style::Theme& {
            return name == "light" ? lightTheme : darkTheme;
        };

        lumina::core::State<int> clickCount(0);
        lumina::core::State<std::vector<std::string>> items(std::vector<std::string>{});
        lumina::core::State<FormState> form(FormState{});
        lumina::core::State<float> listScrollOffset(0.0f);
        int nextItemId = 1;

        // buildUi takes the current connections snapshot as a parameter
        // rather than reading server.connections() itself, because the
        // very first call below (building the static page baked into
        // Server's constructor) happens *before* that Server exists --
        // there is nothing to call .connections() on yet. Every call after
        // that first one is made through server.renderOn() further down,
        // which supplies the real, current snapshot.
        auto buildUi = [&](const std::vector<lumina::net::ConnectionInfo>& connectionsIn) {
            auto connections = connectionsIn;
            std::ranges::sort(connections, {}, &lumina::net::ConnectionInfo::id);
            const FormState& form_ = form.get();
            const lumina::style::Theme& theme = pickTheme(form_.themeName);

            // --- Theme card: dark/light switch ----------------------------
            Label themeCardLabel("theme-label", "Theme");
            themeCardLabel.style().textColor = theme.textMuted;
            RadioGroup themePicker("theme-picker", {{"dark", "Dark"}, {"light", "Light"}}, form_.themeName);
            themePicker.onChange([&form](const std::string& value) {
                if (value != "dark" && value != "light") return;
                form.update([&value](FormState current) {
                    current.themeName = value;
                    return current;
                });
            });
            Card themeCard("theme-card");
            themeCard.style().background = theme.surface;
            themeCard.style().border = Border{1.0f, theme.borderColor};
            themeCard.style().textColor = theme.text;
            themeCard.addChild(themeCardLabel.build()).addChild(themePicker.build());

            // --- Header: click counter + mode picker ---------------------
            Button incrementButton("inc-btn", "Increment");
            incrementButton.style() = lumina::style::presets::control(theme);
            incrementButton.onClick([&clickCount](const std::string&) {
                clickCount.update([](int value) { return value + 1; });
            });
            Tooltip incrementTooltip("inc-btn-tooltip", "Click to increment the counter");

            Label countLabel("count", "Count: " + std::to_string(clickCount.get()));
            countLabel.style().fontSize = 28;
            countLabel.style().textColor = theme.text;

            Picker modePicker("mode-picker", {{"a", "Mode A"}, {"b", "Mode B"}}, "a");
            modePicker.style() = lumina::style::presets::control(theme);
            // Nothing else on the page depends on the chosen mode -- this
            // handler exists purely so Picker's own change event has
            // somewhere to go, matching every other widget on this page.
            modePicker.onChange([](const std::string&) {});

            Row header("header");
            header.style().gap = 12;
            header.style().alignItems = Align::Center;
            header.addChild(countLabel.build());
            header.addChild(incrementTooltip.wrap(incrementButton.build()));
            header.addChild(modePicker.build());

            // --- Item list: the only AddChildOp/RemoveChildOp demo -------
            Button addItemButton("add-item-btn", "Add Item");
            addItemButton.style() = lumina::style::presets::control(theme);
            addItemButton.onClick([&items, &nextItemId](const std::string&) {
                items.update([&nextItemId](std::vector<std::string> current) {
                    current.push_back("Item " + std::to_string(nextItemId++));
                    return current;
                });
            });
            Button removeItemButton("remove-item-btn", "Remove Item");
            removeItemButton.style() = lumina::style::presets::control(theme);
            removeItemButton.onClick([&items](const std::string&) {
                // No-op, not an error, on an empty list.
                items.update([](std::vector<std::string> current) {
                    if (!current.empty()) current.pop_back();
                    return current;
                });
            });

            Row itemControls("item-controls");
            itemControls.style().gap = 12;
            itemControls.addChild(addItemButton.build()).addChild(removeItemButton.build());

            Style itemStyle = lumina::style::presets::surface(theme);
            itemStyle.padding = EdgeInsets::symmetric(6, 12);
            Column itemList("item-list");
            itemList.style().gap = 6;
            for (const auto& item : items.get()) {
                Label itemLabel("item-" + item, item);
                itemLabel.style() = itemStyle;
                itemList.addChild(itemLabel.build());
            }

            // --- Live connections table ------------------------------------
            Table connectionsTable("connections", {"Connection ID"});
            connectionsTable.style() = lumina::style::presets::surface(theme);
            connectionsTable.style().padding = EdgeInsets::all(8);
            for (const auto& connection : connections) {
                connectionsTable.addRow(std::to_string(connection.id), {std::to_string(connection.id)});
            }

            // --- Profile card ----------------------------------------------
            const std::string initials = form_.name.empty()
                ? "?"
                : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(form_.name[0]))));
            Avatar profileAvatar("profile-avatar", initials, 32.0f);
            profileAvatar.style().background = theme.primary;
            profileAvatar.style().textColor = theme.background;

            Label nameLabel("name-label", "Name");
            nameLabel.style().textColor = theme.textMuted;
            Row profileHeader("profile-header");
            profileHeader.style().gap = 8;
            profileHeader.style().alignItems = Align::Center;
            profileHeader.addChild(profileAvatar.build()).addChild(nameLabel.build());

            TextInput nameInput("name-input", form_.name, "Enter your name");
            nameInput.style() = lumina::style::presets::control(theme);
            nameInput.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.name = value;
                    return current;
                });
            });

            Checkbox subscribeCheckbox("subscribe-checkbox", "Subscribe to updates", form_.subscribed);
            subscribeCheckbox.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.subscribed = (value == "true");
                    return current;
                });
            });

            Switch notificationsSwitch("notifications-switch", "Notifications", form_.notifications);
            notificationsSwitch.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.notifications = (value == "true");
                    return current;
                });
            });

            Label volumeLabel("volume-label", "Volume: " + std::to_string(static_cast<int>(form_.volume)));
            volumeLabel.style().textColor = theme.textMuted;
            Slider volumeSlider("volume-slider", 0, 100, form_.volume);
            volumeSlider.onChange([&form](const std::string& value) {
                try {
                    const double parsed = std::stod(value);
                    form.update([parsed](FormState current) {
                        current.volume = parsed;
                        return current;
                    });
                } catch (const std::exception&) {
                    // Ignore malformed input rather than crash.
                }
            });
            ProgressBar volumeProgress("volume-progress", form_.volume / 100.0);
            volumeProgress.style().textColor = theme.primary;

            Divider formDivider("form-divider");
            formDivider.style().background = theme.borderColor;
            formDivider.style().margin = EdgeInsets::symmetric(4, 0);

            RadioGroup planPicker(
                "plan-picker", {{"basic", "Basic"}, {"pro", "Pro"}, {"enterprise", "Enterprise"}}, form_.plan);
            planPicker.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.plan = value;
                    return current;
                });
            });

            Badge subscribedBadge("subscribed-badge", form_.subscribed ? "Subscribed" : "Not subscribed");
            subscribedBadge.style().background = form_.subscribed ? theme.primary : theme.borderColor;
            subscribedBadge.style().textColor = theme.background;
            Spinner loadingSpinner("loading-spinner", 16);
            loadingSpinner.style().textColor = theme.primary;
            Row badgeRow("badge-row");
            badgeRow.style().gap = 8;
            badgeRow.style().alignItems = Align::Center;
            badgeRow.addChild(subscribedBadge.build()).addChild(loadingSpinner.build());

            // Removable Chips: one shared target ("profile-tags") covers
            // however many tags currently exist -- see
            // Chip::setRemoveTarget's own doc comment.
            Row tagsRow("tags-row");
            tagsRow.style().gap = 6;
            tagsRow.style().alignItems = Align::Center;
            for (const auto& tag : form_.tags) {
                Chip tagChip("tag-chip-" + tag, tag, /*removable=*/true);
                tagChip.style().background = theme.surface;
                tagChip.style().border = Border{1.0f, theme.borderColor};
                tagChip.style().textColor = theme.text;
                // setRemoveTarget() makes this chip's remove button report
                // a click on "profile-tags" (with `tag` as the value)
                // instead of on this chip's own id -- so the handler for
                // it can't live here via Chip::onClick(), which only ever
                // registers against a chip's *own* id (see Chip.h's own
                // doc comment on setRemoveTarget: "the handler belongs on
                // whatever widget owns that id, not here"). It's
                // registered once, directly against the EventRouter, in
                // runGallery() below instead.
                tagChip.setRemoveTarget("profile-tags", tag);
                tagsRow.addChild(tagChip.build());
            }

            Label ageLabel("age-label", "Age: " + std::to_string(static_cast<int>(form_.age)));
            ageLabel.style().textColor = theme.textMuted;
            NumberInput ageInput("age-input", form_.age, 0.0, 130.0, 1.0);
            ageInput.style() = lumina::style::presets::control(theme);
            ageInput.onChange([&form](const std::string& value) {
                try {
                    const double parsed = std::stod(value);
                    form.update([parsed](FormState current) {
                        current.age = parsed;
                        return current;
                    });
                } catch (const std::exception&) {
                    // Ignore malformed input rather than crash.
                }
            });

            // Pickers demo: DatePicker/TimePicker/ColorPicker side by
            // side, one Label summarizing all three current values --
            // see FormState::birthday/alarmTime/accentColor above for why
            // these are stored as their widgets' own native value formats
            // rather than a parsed date/time/color type.
            Label pickersLabel(
                "pickers-label", "Birthday: " + form_.birthday + "  ·  Alarm: " + form_.alarmTime +
                                      "  ·  Accent: " + form_.accentColor);
            pickersLabel.style().textColor = theme.textMuted;

            DatePicker birthdayPicker("birthday-picker", form_.birthday);
            birthdayPicker.style() = lumina::style::presets::control(theme);
            birthdayPicker.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.birthday = value;
                    return current;
                });
            });

            TimePicker alarmPicker("alarm-picker", form_.alarmTime);
            alarmPicker.style() = lumina::style::presets::control(theme);
            alarmPicker.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.alarmTime = value;
                    return current;
                });
            });

            // No presets::control() here -- ColorPicker gets its own
            // default sizing from .lumina-colorpicker (see www/index.html)
            // that a text-field preset would only fight with (padding
            // meant for a text box, applied to a small square swatch).
            ColorPicker accentPicker("accent-picker", form_.accentColor);
            accentPicker.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.accentColor = value;
                    return current;
                });
            });

            Row pickersRow("pickers-row");
            pickersRow.style().gap = 8;
            pickersRow.style().alignItems = Align::Center;
            pickersRow.addChild(birthdayPicker.build())
                .addChild(alarmPicker.build())
                .addChild(accentPicker.build());

            Label bioLabel("bio-label", "Bio (" + std::to_string(form_.bio.size()) + " characters)");
            bioLabel.style().textColor = theme.textMuted;
            TextArea bioInput("bio-input", form_.bio, 3);
            bioInput.style() = lumina::style::presets::control(theme);
            bioInput.onChange([&form](const std::string& value) {
                form.update([&value](FormState current) {
                    current.bio = value;
                    return current;
                });
            });

            Card formCard("form-card");
            formCard.style().background = theme.surface;
            formCard.style().border = Border{1.0f, theme.borderColor};
            formCard.style().textColor = theme.text;
            formCard.addChild(profileHeader.build())
                .addChild(nameInput.build())
                .addChild(subscribeCheckbox.build())
                .addChild(notificationsSwitch.build())
                .addChild(volumeLabel.build())
                .addChild(volumeSlider.build())
                .addChild(volumeProgress.build())
                .addChild(formDivider.build())
                .addChild(planPicker.build())
                .addChild(badgeRow.build())
                .addChild(tagsRow.build())
                .addChild(ageLabel.build())
                .addChild(ageInput.build())
                .addChild(pickersLabel.build())
                .addChild(pickersRow.build())
                .addChild(bioLabel.build())
                .addChild(bioInput.build());

            // --- Advanced card: Tabs, Expansion, Dialog trigger, Menu ------
            Tabs infoTabs("info-tabs", form_.activeTab);
            infoTabs.onClick([&form](const std::string& value) {
                if (value.empty()) return;
                form.update([&value](FormState current) {
                    current.activeTab = value;
                    return current;
                });
            });
            infoTabs.addTab(
                "tab1", "Overview",
                lumina::core::VNode(
                    "tab1-content", "<div id=\"tab1-content\" style=\"padding-top:8px;\">"
                                     "State&lt;T&gt; on the server, a keyed VNode diff, patches over WebSocket."
                                     "</div>"));
            infoTabs.addTab(
                "tab2", "Settings",
                lumina::core::VNode(
                    "tab2-content", "<div id=\"tab2-content\" style=\"padding-top:8px;\">"
                                     "The Profile card above is real server-side state -- refresh and it's "
                                     "still there.</div>"));

            Expansion advancedExpansion(
                "advanced-expansion", "What's actually happening here?", form_.advancedExpanded);
            advancedExpansion.onClick([&form](const std::string&) {
                form.update([](FormState current) {
                    current.advancedExpanded = !current.advancedExpanded;
                    return current;
                });
            });
            advancedExpansion.setContent(lumina::core::VNode(
                "advanced-body-text",
                "<div id=\"advanced-body-text\" style=\"font-size:0.9rem;color:" + theme.textMuted.toCss() +
                    ";\">Every widget on this page is plain C++ describing a tree; the diff engine figures out "
                    "what changed between renders and sends only that.</div>"));

            Button openDialogButton("open-dialog-btn", "Show Info");
            openDialogButton.style() = lumina::style::presets::control(theme);
            openDialogButton.onClick([&form](const std::string&) {
                form.update([](FormState current) {
                    current.dialogOpen = true;
                    return current;
                });
            });

            Menu actionsMenu("actions-menu", "Actions", form_.actionsMenuOpen);
            actionsMenu.style() = lumina::style::presets::control(theme);
            // Empty value: the trigger itself was clicked (toggle open).
            // Non-empty value: the clicked item's own id -- see Menu.h's
            // doc comment. Choosing an item always closes the menu
            // afterward.
            actionsMenu.onClick([&form, &clickCount](const std::string& value) {
                if (value.empty()) {
                    form.update([](FormState current) {
                        current.actionsMenuOpen = !current.actionsMenuOpen;
                        return current;
                    });
                    return;
                }
                if (value == "reset") clickCount.set(0);
                form.update([&value](FormState current) {
                    current.lastAction = value == "reset" ? "Reset counter" : "Say hello";
                    current.actionsMenuOpen = false;
                    return current;
                });
            });
            actionsMenu.addItem("reset", "Reset counter");
            actionsMenu.addItem("greet", "Say hello");

            Label lastActionLabel(
                "last-action-label",
                "Last menu action: " + (form_.lastAction.empty() ? "none" : form_.lastAction));
            lastActionLabel.style().textColor = theme.textMuted;

            Card advancedCard("advanced-card");
            advancedCard.style().background = theme.surface;
            advancedCard.style().border = Border{1.0f, theme.borderColor};
            advancedCard.style().textColor = theme.text;
            advancedCard.addChild(infoTabs.build())
                .addChild(advancedExpansion.build())
                .addChild(openDialogButton.build())
                .addChild(actionsMenu.build())
                .addChild(lastActionLabel.build());

            // --- Links row: Image + Link -----------------------------------
            Image logoImage("logo-image", "https://picsum.photos/id/1025/64", "A placeholder logo image");
            Image bannerImage("banner-image", "https://picsum.photos/id/1015/64", "A placeholder banner image");
            Link docsLink("docs-link", "Documentation", "https://example.com/docs");
            docsLink.style().textColor = theme.primary;
            Link aboutLink("about-link", "About", "https://example.com/about");
            aboutLink.style().textColor = theme.primary;

            Row linksRow("links-row");
            linksRow.style().gap = 12;
            linksRow.style().alignItems = Align::Center;
            linksRow.addChild(logoImage.build())
                .addChild(bannerImage.build())
                .addChild(docsLink.build())
                .addChild(aboutLink.build());

            // --- Virtualized list: 200 rows, a handful of DOM nodes --------
            Label bigListLabel("big-list-label", "Virtualized list (200 rows)");
            bigListLabel.style().textColor = theme.textMuted;

            constexpr int kListItemCount = 200;
            constexpr float kListRowHeight = 36.0f;
            constexpr float kListViewportHeight = 240.0f;
            ListView bigList("big-list", kListItemCount, kListRowHeight, kListViewportHeight);
            bigList.style().border = Border{1.0f, theme.borderColor};
            bigList.style().cornerRadius = 6;
            bigList.setScrollOffset(listScrollOffset.get());
            bigList.setItemBuilder([&theme](int index) {
                const std::string rowId = "big-list-item-" + std::to_string(index);
                std::string rowCss = "display:flex;align-items:center;height:100%;box-sizing:border-box;"
                                      "padding:0 12px;border-bottom:1px solid " +
                                      theme.borderColor.toCss() + ";color:" + theme.text.toCss() + ";";
                if (index % 2 == 1) rowCss += "background-color:" + theme.surface.toCss() + ";";
                return lumina::core::VNode(
                    rowId, "<div id=\"" + rowId + "\" style=\"" + lumina::core::escapeHtml(rowCss) +
                               "\">Item #" + std::to_string(index) + "</div>");
            });

            Card listCard("list-card");
            listCard.style().background = theme.surface;
            listCard.style().border = Border{1.0f, theme.borderColor};
            listCard.addChild(bigListLabel.build()).addChild(bigList.build());

            // --- Charts: one dataset, two views ----------------------------
            // Plain SVG generated server-side, no client-side charting
            // library -- see Chart.h's own doc comment for why. Fed from
            // the same `items` State the item list above uses, so adding/
            // removing an item visibly redraws both charts through the
            // ordinary diff/patch path, with nothing chart-specific
            // anywhere in the client. Series colors come from `theme`
            // rather than Chart's own built-in palette, to show that
            // charts theme like every other widget here.
            Label chartLabel("chart-label", "Charts (SVG, rendered server-side)");
            chartLabel.style().textColor = theme.textMuted;

            std::vector<double> itemValues;
            std::vector<std::string> itemLabels;
            for (std::size_t i = 0; i < items.get().size(); ++i) {
                // Synthetic but deterministic per index -- this demo's
                // items carry no numeric payload of their own, and a
                // fixed formula keeps the chart stable across renders
                // instead of jittering on every unrelated re-render.
                itemValues.push_back(static_cast<double>(20 + (i * 29) % 70));
                itemLabels.push_back("#" + std::to_string(i + 1));
            }

            Chart itemsLine("items-line-chart", Chart::Kind::Line, 440, 200);
            itemsLine.setLabels(itemLabels)
                .addSeries({.name = "Items", .values = itemValues, .color = theme.primary});

            Chart itemsBar("items-bar-chart", Chart::Kind::Bar, 440, 200);
            itemsBar.setLabels(itemLabels)
                .addSeries({.name = "Items", .values = itemValues, .color = theme.success});

            Card chartCard("chart-card");
            chartCard.style().background = theme.surface;
            chartCard.style().border = Border{1.0f, theme.borderColor};
            chartCard.addChild(chartLabel.build())
                .addChild(itemsLine.build())
                .addChild(itemsBar.build());

            // --- Assemble ----------------------------------------------------
            Column appRoot("app-root");
            appRoot.style().gap = 16;
            appRoot.style().alignItems = Align::Stretch;
            appRoot.style().background = theme.background;
            appRoot.style().padding = EdgeInsets::all(24);
            appRoot.style().cornerRadius = 12;
            appRoot.addChild(themeCard.build());
            appRoot.addChild(header.build());
            appRoot.addChild(itemControls.build());
            appRoot.addChild(itemList.build());
            appRoot.addChild(connectionsTable.build());
            appRoot.addChild(formCard.build());
            appRoot.addChild(advancedCard.build());
            appRoot.addChild(linksRow.build());
            appRoot.addChild(chartCard.build());
            appRoot.addChild(listCard.build());

            // Dialog: not added to the tree at all while closed -- see its
            // own doc comment. Appended last since, being position:fixed,
            // its DOM position relative to everything else is irrelevant.
            if (form_.dialogOpen) {
                Dialog infoDialog("info-dialog", "About Lumina");
                infoDialog.style().background = theme.surface;
                infoDialog.style().border = Border{1.0f, theme.borderColor};
                infoDialog.style().textColor = theme.text;
                // The dialog's own built-in close control reports a click
                // on the dialog's own id.
                infoDialog.onClick([&form](const std::string&) {
                    form.update([](FormState current) {
                        current.dialogOpen = false;
                        return current;
                    });
                });
                infoDialog.setContent(lumina::core::VNode(
                    "dialog-body",
                    "<p id=\"dialog-body\">A reactive C++23 web UI framework -- this whole page is server "
                    "state, diffed and patched over a WebSocket.</p>"));
                appRoot.addChild(infoDialog.build());
            }

            return appRoot.build();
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
