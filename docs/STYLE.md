# Style

Every widget/layout has a `.style()` returning a `Style&`, and an
`.attributes()` returning an `Attributes&`. Both compile straight to
inline CSS / HTML attributes — no stylesheet, no class-name system.

## `Style`

[`Style.h`](../include/lumina/style/Style.h)

One shared struct covering background, border, corner radius, opacity,
an `elevation` preset scale (0–5, Material-Design-style box-shadow),
typography, spacing (`padding`/`margin` via `EdgeInsets`), and the full
flexbox property set (`flexGrow`/`flexShrink`/`flexBasis`/`alignSelf`/
`order`, plus container-level `gap`/`alignItems`/`justifyContent`/
`flexWrap`).

```cpp
button.style().background = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
button.style().cornerRadius = 8;
button.style().padding = lumina::style::EdgeInsets::symmetric(8, 16);
```

One struct, not separate container/item/leaf types — a `Button`'s
flex-item fields are simply unused rather than needing their own type.
`Style::rawCss` is the escape hatch for anything not modeled as a typed
field.

## `Color`

[`Color.h`](../include/lumina/style/Color.h)

8-bit-per-channel RGBA, with a separate float alpha.

```cpp
auto c = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
auto lighter = c.lighten(0.2f);
auto translucent = c.withAlpha(0.5f);
auto parsed = lumina::style::Color::fromHex("#4c8dff");
```

## `Length`

[`Length.h`](../include/lumina/style/Length.h)

A CSS length for `Style::width`/`height`: fixed pixels, a percentage, or
`auto`.

```cpp
panel.style().width = lumina::style::Length::px(240);
panel.style().height = lumina::style::Length::percent(100);
```

## `Theme`

[`Theme.h`](../include/lumina/style/Theme.h)

A named palette plus base typography (including semantic `success`/
`warning`/`danger`/`info` colors), applied by reading its fields
directly when building each widget's `Style` — not a CSS-variable
cascade. Swapping themes means rebuilding the tree with a different
`Theme` in scope, same as any other state-driven re-render.

## `Attributes`

[`Attributes.h`](../include/lumina/style/Attributes.h)

An ordered bag of arbitrary HTML attribute name/value pairs — the
escape hatch for anything `Style` doesn't model as a typed field
(`aria-*`, `data-*`, `title`, `tabindex`, ...).

```cpp
button.attributes().set("aria-label", "Increment counter");
```

Patches independently of style and children, same as `Style` itself.

## `EdgeInsets`

[`EdgeInsets.h`](../include/lumina/style/EdgeInsets.h)

Space on each of the four edges — the shape `padding` and `margin`
share.

```cpp
lumina::style::EdgeInsets::all(8);
lumina::style::EdgeInsets::symmetric(/*vertical=*/8, /*horizontal=*/16);
```

## `Presets`

[`Presets.h`](../include/lumina/style/Presets.h)

A handful of ready-made `Style`s built from a `Theme`, e.g.
`presets::control(theme)` for the shared interactive-control look
(surface background, subtle border, rounded corners, padding) used by
buttons and pickers.

## `ColorScheme`

[`ColorScheme.h`](../include/lumina/style/ColorScheme.h)

Infers a CSS `color-scheme: light|dark;` declaration from a `Style`'s
`background`, so native browser chrome (`DatePicker`/`TimePicker`'s
calendar/clock popovers, `ColorPicker`'s swatch picker) matches a dark
theme instead of rendering with default light chrome.
