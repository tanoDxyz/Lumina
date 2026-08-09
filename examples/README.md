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
| Avatar | [`avatar_example.cpp`](avatar_example.cpp) | `lumina_example_avatar` |
| Badge | [`badge_example.cpp`](badge_example.cpp) | `lumina_example_badge` |
| Button | [`button_example.cpp`](button_example.cpp) | `lumina_example_button` |
| Checkbox | [`checkbox_example.cpp`](checkbox_example.cpp) | `lumina_example_checkbox` |
| Chip | [`chip_example.cpp`](chip_example.cpp) | `lumina_example_chip` |
| Dialog | [`dialog_example.cpp`](dialog_example.cpp) | `lumina_example_dialog` |
| Divider | [`divider_example.cpp`](divider_example.cpp) | `lumina_example_divider` |
| Expansion | [`expansion_example.cpp`](expansion_example.cpp) | `lumina_example_expansion` |
| Image | [`image_example.cpp`](image_example.cpp) | `lumina_example_image` |
| Label | [`label_example.cpp`](label_example.cpp) | `lumina_example_label` |
| Link | [`link_example.cpp`](link_example.cpp) | `lumina_example_link` |
| ListView | [`listview_example.cpp`](listview_example.cpp) | `lumina_example_listview` |
| Menu | [`menu_example.cpp`](menu_example.cpp) | `lumina_example_menu` |
| NumberInput | [`numberinput_example.cpp`](numberinput_example.cpp) | `lumina_example_numberinput` |
| Picker | [`picker_example.cpp`](picker_example.cpp) | `lumina_example_picker` |
| ProgressBar | [`progressbar_example.cpp`](progressbar_example.cpp) | `lumina_example_progressbar` |
| RadioGroup | [`radiogroup_example.cpp`](radiogroup_example.cpp) | `lumina_example_radiogroup` |
| Slider | [`slider_example.cpp`](slider_example.cpp) | `lumina_example_slider` |
| Spinner | [`spinner_example.cpp`](spinner_example.cpp) | `lumina_example_spinner` |
| Switch | [`switch_example.cpp`](switch_example.cpp) | `lumina_example_switch` |
| Table | [`table_example.cpp`](table_example.cpp) | `lumina_example_table` |
| Tabs | [`tabs_example.cpp`](tabs_example.cpp) | `lumina_example_tabs` |
| TextArea | [`textarea_example.cpp`](textarea_example.cpp) | `lumina_example_textarea` |
| TextInput | [`textinput_example.cpp`](textinput_example.cpp) | `lumina_example_textinput` |
| Tooltip | [`tooltip_example.cpp`](tooltip_example.cpp) | `lumina_example_tooltip` |

Each one is deliberately small: one (occasionally two) `State<T>`, the one
widget it's named after, and just enough surrounding UI (usually a `Label`)
to see that widget's own state changing on screen. Divider and Link are the
two exceptions with no `State` at all and no render-wiring -- both are
purely static (Divider draws a line, Link just navigates the browser
directly with no server round trip), and each file says so explicitly.

## The gallery: every widget, one app

[`gallery_example.cpp`](gallery_example.cpp) (target `lumina_example_gallery`)
is the "kitchen sink" capstone: all 25 widgets above, together, wired to
real server-side state in a single running page -- a click counter, an
add/remove item list, a live connections table, a Profile card, an Advanced
card (Tabs/Expansion/Dialog/Menu), an Image/Link row, and a 200-row
virtualized ListView. Unlike every widget file above, it does **not** offer
a `--style` choice -- it's not a style comparison, it's built with the
explicit `.build()`/`.addChild()` style throughout, the same style
`main.cpp`'s own demo used before being trimmed down to a bare `Server`
run-flow (see `main.cpp`'s own doc comment). For a focused, two-styles
side-by-side look at any one widget, see that widget's own file instead.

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
