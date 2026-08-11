# Examples

One standalone program per widget, each its own server. Every file follows
the same shape (see [`button_example.cpp`](button_example.cpp), the
reference every other file matches): `run<Widget>Dsl()` and
`run<Widget>Explicit()` build and serve the *identical* app two ways — the
Builder DSL vs. the traditional `.build()`/`.addChild()` style (see
[`lumina/core/Builder.h`](../include/lumina/core/Builder.h)) — and a
one-line `main()` picks between them via `--style=dsl|explicit` (default
`dsl`), using the shared dispatcher in [`support/ExampleCli.h`](support/ExampleCli.h).

```bash
cmake --build cmake-build-debug --target lumina_example_button
./cmake-build-debug/examples/lumina_example_button --port=8090
./cmake-build-debug/examples/lumina_example_button --port=8090 --style=explicit
```

Every other server flag (`--host`, `--log-level`, ...) works the same as
`main.cpp` — see `ConfigLoader::printUsage()`.

## Widget catalog

| Widget | File | Target |
|---|---|---|
| Alert | [`alert_example.cpp`](alert_example.cpp) | `lumina_example_alert` |
| Autocomplete | [`autocomplete_example.cpp`](autocomplete_example.cpp) | `lumina_example_autocomplete` |
| Avatar | [`avatar_example.cpp`](avatar_example.cpp) | `lumina_example_avatar` |
| Badge | [`badge_example.cpp`](badge_example.cpp) | `lumina_example_badge` |
| Breadcrumb | [`breadcrumb_example.cpp`](breadcrumb_example.cpp) | `lumina_example_breadcrumb` |
| Button | [`button_example.cpp`](button_example.cpp) | `lumina_example_button` |
| Calendar | [`calendar_example.cpp`](calendar_example.cpp) | `lumina_example_calendar` |
| Chart | [`chart_example.cpp`](chart_example.cpp) | `lumina_example_chart` |
| Checkbox | [`checkbox_example.cpp`](checkbox_example.cpp) | `lumina_example_checkbox` |
| Chip | [`chip_example.cpp`](chip_example.cpp) | `lumina_example_chip` |
| ColorPicker | [`colorpicker_example.cpp`](colorpicker_example.cpp) | `lumina_example_colorpicker` |
| Combobox | [`combobox_example.cpp`](combobox_example.cpp) | `lumina_example_combobox` |
| DatePicker | [`datepicker_example.cpp`](datepicker_example.cpp) | `lumina_example_datepicker` |
| Dialog | [`dialog_example.cpp`](dialog_example.cpp) | `lumina_example_dialog` |
| Divider | [`divider_example.cpp`](divider_example.cpp) | `lumina_example_divider` |
| Expansion | [`expansion_example.cpp`](expansion_example.cpp) | `lumina_example_expansion` |
| FileUpload | [`fileupload_example.cpp`](fileupload_example.cpp) | `lumina_example_fileupload` |
| Gauge | [`gauge_example.cpp`](gauge_example.cpp) | `lumina_example_gauge` |
| GlowButton | [`glow_button_example.cpp`](glow_button_example.cpp) | `lumina_example_glowbutton` |
| HttpRoutes (framework, not a widget) | [`http_routes_example.cpp`](http_routes_example.cpp) | `lumina_example_http_routes` |
| Image | [`image_example.cpp`](image_example.cpp) | `lumina_example_image` |
| Knob | [`knob_example.cpp`](knob_example.cpp) | `lumina_example_knob` |
| Label | [`label_example.cpp`](label_example.cpp) | `lumina_example_label` |
| Link | [`link_example.cpp`](link_example.cpp) | `lumina_example_link` |
| LiveChart | [`live_chart_example.cpp`](live_chart_example.cpp) | `lumina_example_livechart` |
| ListView | [`listview_example.cpp`](listview_example.cpp) | `lumina_example_listview` |
| LogPanel | [`live_log_example.cpp`](live_log_example.cpp) | `lumina_example_logpanel` |
| Menu | [`menu_example.cpp`](menu_example.cpp) | `lumina_example_menu` |
| NotificationCenter | [`notification_example.cpp`](notification_example.cpp) | `lumina_example_notificationcenter` |
| NumberInput | [`numberinput_example.cpp`](numberinput_example.cpp) | `lumina_example_numberinput` |
| Picker | [`picker_example.cpp`](picker_example.cpp) | `lumina_example_picker` |
| ProgressBar | [`progressbar_example.cpp`](progressbar_example.cpp) | `lumina_example_progressbar` |
| RadioGroup | [`radiogroup_example.cpp`](radiogroup_example.cpp) | `lumina_example_radiogroup` |
| Rating | [`rating_example.cpp`](rating_example.cpp) | `lumina_example_rating` |
| Responsive (layout) | [`responsive_example.cpp`](responsive_example.cpp) | `lumina_example_responsive` |
| ServerStats (framework, not a widget) | [`server_stats_example.cpp`](server_stats_example.cpp) | `lumina_example_server_stats` |
| Slider | [`slider_example.cpp`](slider_example.cpp) | `lumina_example_slider` |
| SortableList | [`sortablelist_example.cpp`](sortablelist_example.cpp) | `lumina_example_sortablelist` |
| Spinner | [`spinner_example.cpp`](spinner_example.cpp) | `lumina_example_spinner` |
| Splitter | [`splitter_example.cpp`](splitter_example.cpp) | `lumina_example_splitter` |
| Switch | [`switch_example.cpp`](switch_example.cpp) | `lumina_example_switch` |
| Stepper | [`stepper_example.cpp`](stepper_example.cpp) | `lumina_example_stepper` |
| Table | [`table_example.cpp`](table_example.cpp) | `lumina_example_table` |
| Tabs | [`tabs_example.cpp`](tabs_example.cpp) | `lumina_example_tabs` |
| TagInput | [`taginput_example.cpp`](taginput_example.cpp) | `lumina_example_taginput` |
| TextArea | [`textarea_example.cpp`](textarea_example.cpp) | `lumina_example_textarea` |
| TextInput | [`textinput_example.cpp`](textinput_example.cpp) | `lumina_example_textinput` |
| Timeline | [`timeline_example.cpp`](timeline_example.cpp) | `lumina_example_timeline` |
| TimePicker | [`timepicker_example.cpp`](timepicker_example.cpp) | `lumina_example_timepicker` |
| Tooltip | [`tooltip_example.cpp`](tooltip_example.cpp) | `lumina_example_tooltip` |
| Tree | [`tree_example.cpp`](tree_example.cpp) | `lumina_example_tree` |

Each file is small: one or two `State<T>`, the widget it's named after, and
just enough surrounding UI (usually a `Label`) to see its state change on
screen. A few are worth knowing about specifically:

- **Divider, Link** — no `State` at all; purely static (a line, and a
  client-side navigation link with no server round trip).
- **LiveChart, LogPanel, NotificationCenter** — data lives in a long-lived
  object mutated in place by `Server::runEvery()`, not rebuilt from
  `State<T>` each render. No `--style` choice (nothing to compare).
- **Knob, Splitter, SortableList** — built on the pointer-drag primitive
  (`data-lumina-drag`, see `www/index.html`), reporting a continuous drag
  gesture rather than click/change/scroll.
- **Autocomplete, TagInput** — built on the live `input` event (every
  keystroke, not just blur/Enter like `change`). TagInput also needs
  `data-lumina-clear-on` to commit a pill without losing a fast
  type-then-comma burst.
- **FileUpload** — the only widget that doesn't use the WebSocket patch
  pipeline: selecting a file POSTs straight to `POST /upload/:id` (see
  `Server::onUpload()`), streamed to disk chunk by chunk, never buffered
  whole in memory.
- **HttpRoutes, ServerStats** — not widgets; they demonstrate core
  framework capability (custom HTTP routes / server introspection) rather
  than a new `lumina/widgets/` class. See each file's own top comment.
- **Responsive** — the only layout example, and the only one *not* built
  on `Server::renderOn()`/`renderAll()`: each connection gets its own
  device-specific tree via a hand-written per-connection render loop, since
  a phone and desktop watching the same page must see different layouts.

## The gallery: every widget, one app

[`gallery_example.cpp`](gallery_example.cpp) (target `lumina_example_gallery`)
is the "kitchen sink" capstone — every widget above, together, wired to
real server-side state on one running page. Built from small `buildXyz()`
functions, one per section, each returning a `lumina::core::VNode`; no
`--style` choice, since it's not a style comparison. For a focused,
side-by-side look at any one widget, see that widget's own file instead.

```bash
cmake --build cmake-build-debug --target lumina_example_gallery
./cmake-build-debug/examples/lumina_example_gallery --port=8090
```

## Which style to reach for

The DSL and explicit versions of any widget file produce byte-identical
HTML and wire behavior — neither is more "correct."

- **Builder DSL** — a bare `Widget(...)` statement inside a
  `Row`/`Column`/`Card` body attaches itself automatically. Reads closer to
  how the tree visually nests. One sharp edge: a *named* local registers
  when it goes out of scope, not at its declaration line — see
  [`lumina/core/Builder.h`](../include/lumina/core/Builder.h)'s `@warning`.
- **Explicit** — every widget is a named local, built via `.build()`,
  attached via `.addChild()`. More lines, but every step is visible and
  debuggable. What `gallery_example.cpp` uses throughout.

## Two ways to wire re-rendering

- **`Server::renderOn(buildUi, state...)`** — what every file except
  `button_example.cpp` uses. One line covering any number of `State<T>`s
  plus connection open/close.
- **The explicit form** — what `button_example.cpp` spells out by hand,
  the reference for what `renderOn()` does under the hood:
  ```cpp
  clickCount.subscribe([&](int) { server.renderAll(buildUi); });
  server.onConnectionsChanged([&] { server.renderAll(buildUi); });
  ```
  See `Server::renderOn()`'s doc comment in
  [`lumina/net/Server.hpp`](../include/lumina/net/Server.hpp).

## What's *not* demonstrated here

No example personalizes its tree per connection except Responsive — every
other file broadcasts the same tree (rebuilt per connection, but from
identical shared state) via `Server::renderOn()`/`renderAll(buildFn)`. Per-
connection personalization needs a hand-written render loop; see
`Server::renderAll()`'s doc comment for where that line is and why.
