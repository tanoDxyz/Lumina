# Examples

One standalone program per widget, each its own server -- not a shared
entry point, since each one blocks on its own `server.run()`. Every file
follows the same shape (see [`button_example.cpp`](button_example.cpp), the
reference every other file matches): two functions, `run<Widget>Dsl()` and
`run<Widget>Explicit()`, building and serving the *identical* app two
different ways -- the Builder DSL (a bare `Widget(...)` statement
auto-attaching to its enclosing Row/Column, see
[`lumina/core/Builder.h`](../include/lumina/core/Builder.h)) vs. the
traditional explicit `.build()`/`.addChild()` style -- and a one-line
`main()` that picks between them via `--style=dsl|explicit` (default:
`dsl`), using the shared dispatcher in
[`support/ExampleCli.h`](support/ExampleCli.h).

Run any of them directly:

```bash
cmake --build cmake-build-debug --target lumina_example_button
./cmake-build-debug/examples/lumina_example_button --port=8090
./cmake-build-debug/examples/lumina_example_button --port=8090 --style=explicit
```

Every other server flag (`--host`, `--log-level`, ...) works the same way
it does for `main.cpp` -- see `ConfigLoader::printUsage()` -- `--style` is
stripped out before the rest reaches `ConfigLoader::load`, see
`support/ExampleCli.h`'s own doc comment for why that's the one fiddly part
of an otherwise mechanical dispatcher.

## Widget catalog

| Widget | File | Target |
|---|---|---|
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
| DatePicker | [`datepicker_example.cpp`](datepicker_example.cpp) | `lumina_example_datepicker` |
| Dialog | [`dialog_example.cpp`](dialog_example.cpp) | `lumina_example_dialog` |
| Divider | [`divider_example.cpp`](divider_example.cpp) | `lumina_example_divider` |
| Expansion | [`expansion_example.cpp`](expansion_example.cpp) | `lumina_example_expansion` |
| FileUpload | [`fileupload_example.cpp`](fileupload_example.cpp) | `lumina_example_fileupload` |
| Gauge | [`gauge_example.cpp`](gauge_example.cpp) | `lumina_example_gauge` |
| GlowButton | [`glow_button_example.cpp`](glow_button_example.cpp) | `lumina_example_glowbutton` |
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
| Slider | [`slider_example.cpp`](slider_example.cpp) | `lumina_example_slider` |
| Spinner | [`spinner_example.cpp`](spinner_example.cpp) | `lumina_example_spinner` |
| Splitter | [`splitter_example.cpp`](splitter_example.cpp) | `lumina_example_splitter` |
| Switch | [`switch_example.cpp`](switch_example.cpp) | `lumina_example_switch` |
| Stepper | [`stepper_example.cpp`](stepper_example.cpp) | `lumina_example_stepper` |
| Table | [`table_example.cpp`](table_example.cpp) | `lumina_example_table` |
| Tabs | [`tabs_example.cpp`](tabs_example.cpp) | `lumina_example_tabs` |
| TextArea | [`textarea_example.cpp`](textarea_example.cpp) | `lumina_example_textarea` |
| TextInput | [`textinput_example.cpp`](textinput_example.cpp) | `lumina_example_textinput` |
| Timeline | [`timeline_example.cpp`](timeline_example.cpp) | `lumina_example_timeline` |
| TimePicker | [`timepicker_example.cpp`](timepicker_example.cpp) | `lumina_example_timepicker` |
| Tooltip | [`tooltip_example.cpp`](tooltip_example.cpp) | `lumina_example_tooltip` |
| Tree | [`tree_example.cpp`](tree_example.cpp) | `lumina_example_tree` |

Each one is deliberately small: one (occasionally two) `State<T>`, the one
widget it's named after, and just enough surrounding UI (usually a `Label`)
to see that widget's own state changing on screen. Divider and Link are the
two exceptions with no `State` at all and no render-wiring -- both are
purely static (Divider draws a line, Link just navigates the browser
directly with no server round trip), and each file says so explicitly.
LiveChart (`live_chart_example.cpp`), LogPanel (`live_log_example.cpp`),
and NotificationCenter (`notification_example.cpp`) are a third, fourth,
and fifth, identically-shaped exception: each has `State<T>` (for a
pause toggle and/or a counter) but its actual data lives in a long-lived
`LiveChart`/`LogPanel`/`NotificationCenter` object mutated in place --
by a shared `Server::runEvery()` tick for the first two, by both button
clicks and a second `Server::runEvery()`-driven sweep for the third --
not rebuilt fresh from `State<T>` each render. See each file's own top
comment. All three are also the only files in this catalog with no
`--style` choice, for the same reason.

GlowButton (`glow_button_example.cpp`) isn't an exception to anything --
plain `State<T>`, both styles, same shape as button_example.cpp. It's
here for a different reason: it's a worked example of a *custom* widget,
built without touching Button.h/Button.cpp at all, to show that nothing
about reporting a click back to the server is reserved for this
catalog's own widgets -- see GlowButton.h's and the example's own top
comments for the full explanation.

Knob (`knob_example.cpp`) and Splitter (`splitter_example.cpp`) also
aren't structurally exceptions -- plain `State<T>`, both styles -- but
they're the two widgets in this catalog built on the pointer-drag
primitive (`data-lumina-drag`, see `www/index.html`'s own doc comment),
reporting a continuous drag gesture rather than click/change/scroll.
Click and drag anywhere on Knob's face to see it live; see Knob.h's own
top comment for the angle math and the 270-degree dead-zone reasoning.
Drag Splitter's own handle to resize its two panes live, each holding a
real interactive widget (a Button+Label counter, a Slider+Label) rather
than placeholder content, so it's clear both keep working while the
pane around them resizes; see Splitter.h's own top comment for the
absolute (not incremental) position math and the
`data-lumina-drag-relative-to` primitive extension it needed.

Autocomplete (`autocomplete_example.cpp`) is the same kind of exception,
one primitive over: the first (and, at time of writing, only) widget
built on the live `input` event (see `www/index.html`'s own
`handleInputEvent`), reporting every keystroke rather than waiting for
`change`'s blur/Enter. Type in the browser to see the dropdown filter
live, no need to press Enter or click away first; see TextInput.h's own
doc comment for why `change` stays this catalog's default everywhere
else, and Autocomplete.h's own top comment for why this widget is the
deliberate exception.

FileUpload (`fileupload_example.cpp`) is the last of the three: the
first (and, at time of writing, only) widget in this catalog that
doesn't report through the WebSocket patch pipeline at all. Selecting a
file POSTs its raw bytes straight to `POST /upload/:id` (see
`Server::onUpload()`'s own doc comment); the progress bar tracks the
upload live, purely client-side (no server round trip -- the browser
already knows how many bytes it's sent); once the upload lands, this
example writes it to `./uploads/` and updates the status line the
ordinary way, via `State<T>::set()`. Pick a file in the browser to see
it end to end, or pass `--max-upload-bytes=N` to see the 413 rejection
on an oversized one.

## The gallery: every widget, one app

[`gallery_example.cpp`](gallery_example.cpp) (target `lumina_example_gallery`)
is the "kitchen sink" capstone: every widget in this catalog, together,
wired to real server-side state in a single running page -- a click
counter, a GlowButton (the custom-widget worked example), an add/remove
item list, a live connections table, a Profile card, an Advanced card
(Tabs/Expansion/Dialog/Menu), a Pickers card (DatePicker/TimePicker/
ColorPicker), a Charts card, an Image/Link row, a 200-row virtualized
ListView, a Tree file browser, a Stepper checkout wizard, a Meters card
(Gauge + Rating), a Knob and a Splitter (the pointer-drag primitive's
own widgets -- the Splitter card holds a real Button+Label counter and
Slider+Label in its two panes so resizing is visibly live, not just a
placeholder), a growable Breadcrumb trail, a Calendar on the server's
own current month,
an Autocomplete (the live-input primitive's own widget) searching this
catalog's own widget names, a growing Timeline, a FileUpload (the HTTP
upload primitive's own widget, wired via `Server::onUpload()` rather than
the WebSocket patch pipeline), and a streaming LiveChart/LogPanel pair.
The last two (plus a NotificationCenter overlay, pushed by real actions
elsewhere on the page -- adding/removing an item, switching theme -- not
its own dedicated buttons) are driven by `Server::runEvery()` rather than
click events, the one place this file's otherwise uniform "user action ->
State<T> -> re-render" shape doesn't apply -- see the file's own top
comment for exactly where. For a focused, standalone look at that
timer-driven shape on its own, see `live_chart_example.cpp`/
`live_log_example.cpp`/`notification_example.cpp` instead.

Deliberately modular, not one giant render function: a small `buildXyz()`
function per section, each returning a plain `lumina::core::VNode`, with
`buildGalleryUi()` as the one function that calls all of them and
assembles the result -- `runGallery()` itself never builds a single
widget. Every `buildXyz()` function is free to use the Builder DSL (bare
`Widget(...)` statements auto-attaching to their enclosing Row/Column/Card)
for its *own* children, the style used throughout; see the file's own top
comment for why each one still builds its own top-level Card/Row as a
named local and returns `.build()` explicitly rather than relying on
auto-registration for that outermost step. Unlike every widget file
above, the gallery does **not** offer a `--style` choice -- it's not a
style comparison, it's the "what does a real page actually look like"
capstone. For a focused, two-styles side-by-side look at any one widget,
see that widget's own file instead.

```bash
cmake --build cmake-build-debug --target lumina_example_gallery
./cmake-build-debug/examples/lumina_example_gallery --port=8090
```

## Which style to reach for

The DSL and explicit versions of any one widget file produce byte-identical
HTML and identical wire behavior -- this isn't a case of one being more
"correct" or more capable than the other.

- **Builder DSL**: a bare `Widget(...)` statement, written inside a
  `Row`/`Column`/`Card`'s body, attaches itself as a child automatically --
  no `.addChild()` calls. Reads closer to how the tree visually nests. Has
  one real sharp edge worth knowing before reaching for it on a bigger
  tree: a *named* local variable registers when it goes out of scope, not
  at the line it's declared, which can silently reorder children if mixed
  carelessly with bare temporaries -- see
  [`lumina/core/Builder.h`](../include/lumina/core/Builder.h)'s `@warning`
  for the full explanation and the safe pattern around it.
- **Explicit**: every widget is a named local, built via `.build()`,
  attached via `.addChild()`. More lines for a deeply nested tree, but
  every step is visible and easy to step through in a debugger -- no
  destructor-timing subtlety to reason about. This is the style
  `gallery_example.cpp` uses throughout.

Both are real, supported, permanent parts of the API -- pick per call site,
or per file, based on which reads better for the tree in front of you.

## Two ways to wire re-rendering

Separately from DSL-vs-explicit tree construction, every file also has to
decide how to re-render when its `State<T>` changes and when a connection
opens/closes. Two equally valid options, both fully supported:

- **`Server::renderOn(buildUi, state...)`** -- what every file except
  `button_example.cpp` uses. One line, covering however many `State<T>`s
  are passed to it plus connection-open/close, all at once.
- **The explicit form** -- what `button_example.cpp` alone spells out by
  hand, as the from-scratch reference for what `renderOn()` actually does
  under the hood:
  ```cpp
  clickCount.subscribe([&](int) { server.renderAll(buildUi); });
  server.onConnectionsChanged([&] { server.renderAll(buildUi); });
  ```
  See `Server::renderOn()`'s own doc comment in
  [`lumina/net/Server.hpp`](../include/lumina/net/Server.hpp) for the full
  explanation, including why it's opt-in rather than something `renderAll`
  does automatically.

## What's *not* demonstrated here

No example here personalizes its tree per connection (e.g. via
`Responsive`/`DeviceClass`) -- every file uses the generic
`Server::renderOn()`/`renderAll(buildFn)`, which broadcasts the same tree
(rebuilt per connection, but from identical shared state) to everyone. Per-
connection personalization needs a hand-written per-connection render loop
instead -- see `Server::renderAll()`'s own doc comment in
[`lumina/net/Server.hpp`](../include/lumina/net/Server.hpp) for exactly
where that line is and why.
