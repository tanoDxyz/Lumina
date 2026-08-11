# Widgets

48 widgets, all in `lumina::widgets`, each a small class with a
constructor, `.style()`/`.attributes()`, an optional `.on()`/`.onX()` for
events, and a `.build()` returning a `VNode`. Every one has its own
runnable example in [`examples/`](../examples/README.md) — this page is
the quick-reference; the example is the full working app.

Two ways to attach a widget to a tree — see [`CORE.md`](CORE.md#builder-dsl):

```cpp
// explicit
Button b("inc-btn", "Increment");
row.addChild(b.build());

// builder DSL, inside an open Row/Column/Card body
Button("inc-btn", "Increment");
```

## Which widgets are clickable

Not all of them — clickability isn't universal, it's baked into a widget's
rendered HTML on a per-widget basis. Two independent things make an element
clickable: it needs `data-lumina-event="click"` in its markup (the client
has one delegated `click` listener on `document`, matching by that
attribute — not a per-element listener), and a handler needs to be
registered for `(id, "click")` in the `EventRouter`. Both are required.

**23 widgets ship click (or the same-mechanism input/change) via a generic
`.on()`/`.onClick()`:** Button, GlowButton, Checkbox, RadioGroup, Switch,
Chip, Picker, Combobox, ColorPicker, DatePicker, TimePicker, NumberInput,
TextInput, TextArea, Slider, Knob, Splitter, Dialog, Menu, Expansion, Tabs,
Breadcrumb. **6 more expose named handlers instead** of a generic `.on()`,
same underlying wiring: Alert (`onDismiss`), Stepper (`onClick`), Tree
(`onToggle`/`onSelect`/`onCheck`), Calendar, Autocomplete, TagInput.
**Everything else has none** — Image, Label, Table, Avatar, Badge, Divider,
Timeline, Tooltip, ProgressBar, and the rest — by design: click doesn't
make sense as a default for a static display widget.

To add click behavior to one of those anyway, without touching its source:

```cpp
Image logo("logo-img", "/static/logo.png");
logo.attributes().set("data-lumina-event", "click"); // Image's build() never sets this itself
server.events().on("logo-img", "click", [](const std::string&) { /* ... */ });
```

This works because Image doesn't already claim `data-lumina-event` for
anything — HTML's first-attribute-wins rule means the same trick silently
*fails* on a widget that already sets it internally (e.g. Button). The
permanent version of the same idea is what `GlowButton` demonstrates: a
small custom widget class that hardcodes `data-lumina-event="click"` into
its own `build()` and exposes a real `.onClick()` — see the Buttons & tags
section below and [`glow_button_example.cpp`](../examples/glow_button_example.cpp).

## Inputs & controls

- **TextInput** — single-line text field (`<input type="text">`).
  ```cpp
  TextInput("name-input", /*value=*/"", /*placeholder=*/"Your name");
  ```
- **TextArea** — multi-line text field (`<textarea>`), same `change` event as TextInput.
  ```cpp
  TextArea("bio-input", /*value=*/"", /*rows=*/4);
  ```
- **NumberInput** — numeric field with optional min/max/step.
  ```cpp
  NumberInput("qty-input", /*value=*/1.0, /*min=*/0.0, /*max=*/99.0);
  ```
- **Checkbox** — labeled checkbox; reports the fixed string `"on"`.
  ```cpp
  Checkbox("agree-checkbox", "I agree", /*checked=*/false);
  ```
- **RadioGroup** — mutually-exclusive options.
  ```cpp
  RadioGroup("size-group", {{"s", "Small"}, {"m", "Medium"}}, /*selected=*/"m");
  ```
- **Switch** — toggle switch, semantically identical to Checkbox under a different name.
  ```cpp
  Switch("notify-switch", "Notifications", /*checked=*/true);
  ```
- **Slider** — range slider (`<input type="range">`).
  ```cpp
  Slider("volume-slider", /*min=*/0.0, /*max=*/100.0, /*value=*/50.0);
  ```
- **Picker** — dropdown/select from a fixed option list.
  ```cpp
  Picker("mode-picker", {{"a", "Mode A"}, {"b", "Mode B"}}, /*selected=*/"a");
  ```
- **Combobox** — editable text field plus a click-to-open dropdown of suggestions.
  ```cpp
  Combobox("country-combo", {"USA", "Canada", "UK"}, /*value=*/"");
  ```
- **Autocomplete** — text field with a live-filtered dropdown, reporting every keystroke.
  ```cpp
  Autocomplete("search-input", /*value=*/"", /*placeholder=*/"Search...");
  ```
- **TagInput** — removable pills plus a draft field; type a word then `,` to commit it.
  ```cpp
  TagInput("skills-input", /*tags=*/{"c++"}, /*draft=*/"");
  ```
- **DatePicker** / **TimePicker** — native date/time fields (`<input type="date"|"time">`).
  ```cpp
  DatePicker("start-date", /*value=*/"2026-01-01");
  TimePicker("start-time", /*value=*/"09:00");
  ```
- **ColorPicker** — color swatch field (`<input type="color">`).
  ```cpp
  ColorPicker("theme-color", /*value=*/"#4c8dff");
  ```
- **FileUpload** — file picker with a client-driven progress bar; the only widget that bypasses the WebSocket pipeline — see [`SERVER.md`](SERVER.md#uploads--downloads).
  ```cpp
  FileUpload("avatar-upload", /*statusText=*/"No file selected");
  ```
- **Knob** — rotary input; click-and-drag around a circular face.
  ```cpp
  Knob("gain-knob", /*value=*/50.0, /*min=*/0.0, /*max=*/100.0);
  ```

## Buttons & tags

- **Button** — clickable button (`<button>`); the reference widget for this whole API.
  ```cpp
  Button("inc-btn", "Increment").onClick([&](const std::string&) { count.update(...); });
  ```
- **GlowButton** — a worked example of a *custom* widget built entirely outside `lumina/widgets/` — see [`glow_button_example.cpp`](../examples/glow_button_example.cpp).
- **Chip** — compact pill-shaped tag, optionally removable.
  ```cpp
  Chip("skill-chip", "C++", /*removable=*/true);
  ```
- **Badge** — small pill-shaped status/count indicator, not clickable.
  ```cpp
  Badge("unread-badge", "3");
  ```

## Display & text

- **Label** — plain text (`<span>`), no events.
  ```cpp
  Label("title-label", "Dashboard");
  ```
- **Image** — `<img src="..." alt="...">`.
  ```cpp
  Image("logo-img", "/static/logo.png", "Lumina logo");
  ```
- **Avatar** — small circular identity marker; image once set, else initials.
  ```cpp
  Avatar("user-avatar", "Ada Lovelace");
  ```
- **Divider** — thin horizontal rule separating sections.
  ```cpp
  Divider("section-divider");
  ```
- **Link** — real `<a href>`, client-side navigation, no server round trip.
  ```cpp
  Link("docs-link", "Documentation", "/docs");
  ```
- **Tooltip** — wraps another widget's built `VNode` with a hover-revealed label.
  ```cpp
  Tooltip("help-tooltip", "Click to refresh");
  ```

## Overlays & feedback

- **Alert** — persistent, inline contextual message with a severity level; not a timed overlay (that's NotificationCenter).
  ```cpp
  Alert("form-alert", "3 errors in this form", Alert::Level::Error, /*dismissible=*/true);
  ```
- **NotificationCenter** — stacked, auto-dismissing toast/snackbar queue.
  ```cpp
  NotificationCenter toasts("toast-center");
  toasts.push("Saved", NotificationCenter::Level::Success);
  ```
- **Dialog** — modal overlay: backdrop plus a centered panel.
  ```cpp
  Dialog("confirm-dialog", "Delete item?");
  ```
- **Menu** — click-triggered dropdown of actions.
  ```cpp
  Menu("actions-menu", "Actions");
  ```
- **ProgressBar** — determinate linear progress (rounded track, filled bar).
  ```cpp
  ProgressBar("upload-progress", /*value=*/0.6);
  ```
- **Spinner** — small rotating indeterminate loading indicator.
  ```cpp
  Spinner("loading-spinner", /*sizePx=*/24.0f);
  ```
- **Gauge** — radial single-value meter, server-rendered SVG.
  ```cpp
  Gauge("cpu-gauge", /*value=*/72.0, /*min=*/0.0, /*max=*/100.0);
  ```
- **Rating** — click-to-set star rating.
  ```cpp
  Rating("review-rating", /*value=*/4, /*maxStars=*/5);
  ```

## Navigation & structure

- **Breadcrumb** — clickable path trail; every segment but the last is a link.
  ```cpp
  Breadcrumb crumbs("path-crumbs");
  ```
- **Tabs** — tab strip with one visible panel at a time.
  ```cpp
  Tabs("settings-tabs", /*activeTabId=*/"general");
  ```
- **Expansion** — collapsible section with a clickable chevron header.
  ```cpp
  Expansion("details-expansion", "More details", /*expanded=*/false);
  ```
- **Stepper** — numbered step indicator for multi-step forms/wizards.
  ```cpp
  Stepper("checkout-stepper", steps, /*currentStepId=*/"shipping");
  ```
- **Splitter** — two panes with a draggable resize handle between them.
  ```cpp
  Splitter("main-splitter", /*ratio=*/0.5, /*widthPx=*/600.0f, /*heightPx=*/400.0f);
  ```

## Data & lists

- **Table** — fixed column headers, rows of plain-text cells, each row keyed by its own id.
  ```cpp
  Table table("users-table", {"Name", "Role"});
  table.addRow("row-1", {"Ada", "Engineer"});
  ```
- **ListView** — virtualized, fixed-row-height list; only visible rows (plus overscan) are ever built or sent, regardless of total item count.
  ```cpp
  ListView("big-list", /*itemCount=*/5000, /*itemHeightPx=*/32.0f, /*viewportHeightPx=*/400.0f);
  ```
- **Tree** — expandable/collapsible hierarchical list.
  ```cpp
  Tree files("file-tree");
  ```
- **SortableList** — vertical list where each item has its own drag handle for reordering.
  ```cpp
  SortableList("task-list", {"Design", "Build", "Ship"});
  ```
- **Calendar** — full month-grid date view, a 7-column table of day cells.
  ```cpp
  Calendar("event-calendar", /*year=*/2026, /*month=*/8);
  ```
- **Timeline** — vertical feed of dated/titled entries with a connector line.
  ```cpp
  Timeline activity("activity-timeline");
  ```
- **Chart** — Line/Bar/Pie charts, server-rendered SVG, no client JS.
  ```cpp
  Chart("sales-chart", Chart::Kind::Bar, /*widthPx=*/480.0f, /*heightPx=*/260.0f);
  ```
- **LiveChart** — rolling-window streaming chart, same server-rendered SVG approach as Chart, driven by `Server::runEvery()`.
  ```cpp
  LiveChart metrics("cpu-livechart", LiveChart::Kind::Line, /*capacity=*/60);
  metrics.push("t1", {42.0});
  ```
- **LogPanel** — append-only, auto-scrolling log/console feed.
  ```cpp
  LogPanel log("app-log", /*capacity=*/200, /*rowHeightPx=*/20.0f, /*viewportHeightPx=*/240.0f);
  log.push("server started", LogPanel::Level::Info);
  ```

## Framework internals demonstrated alongside widgets

Two example files aren't a new widget class — they demonstrate core
`Server` capability instead: [`http_routes_example.cpp`](../examples/http_routes_example.cpp)
(custom HTTP routes, uploads, downloads, extra reactive pages — see
[`SERVER.md`](SERVER.md)) and [`server_stats_example.cpp`](../examples/server_stats_example.cpp)
(`Server::stats()`/`connections()` introspection).
