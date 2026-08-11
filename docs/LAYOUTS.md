# Layouts

Containers that arrange already-built `VNode`s (widgets' `.build()`
output), via real CSS flexbox — no layout engine of their own.

## `Row` / `Column`

[`Row.h`](../include/lumina/layouts/Row.h) ·
[`Column.h`](../include/lumina/layouts/Column.h)

Horizontal / vertical flexbox containers. Identical shape, opposite
`flex-direction`.

```cpp
// Explicit style
Row row("controls");
row.style().gap = 12;
row.addChild(incrementButton.build());

// Builder-DSL style — children attach automatically
Row(RowProps{.id = "controls", .gap = 12}, [] {
    Button("inc-btn", "Increment");
    Label("count-label", "0");
});
```

`reverse = true` emits `flex-direction: row-reverse` / `column-reverse`.
Beyond `id`/`reverse`/`gap`, reach for `.style()` after construction —
`alignItems`, `justifyContent`, `flexWrap`, `padding`, `background`, etc.

## `Card`

[`Card.h`](../include/lumina/layouts/Card.h)

A `Column` with a default surface look (background, border-radius,
padding) baked in — the common "panel" container. Same two constructor
forms as Row/Column.

```cpp
Card(CardProps{.id = "profile-card"}, [] {
    Label("name-label", "Ada Lovelace");
    Label("role-label", "Engineer");
});
```

## `Responsive`

[`Responsive.h`](../include/lumina/layouts/Responsive.h) ·
[`DeviceClass.h`](../include/lumina/layouts/DeviceClass.h)

Picks and calls exactly one of up to three registered builders based on
the connecting client's device class — genuine C++ branching, not a CSS
media query, so the *structure* of the tree can differ per device, not
just its styling.

```cpp
Responsive dashboard("dashboard");
dashboard.whenMobile([&] { return buildMobileLayout(); });
dashboard.whenTablet([&] { return buildTabletLayout(); });
dashboard.whenDesktop([&] { return buildDesktopLayout(); });
lumina::core::registerWithCurrentParent(dashboard.build(device));
```

`device` comes from `classifyDevice(reportedDeviceClass, viewportWidth,
viewportHeight)` — primarily the client's own User-Agent plus
touch-capability detection, with viewport size as a last-resort
fallback. Because the tree differs per connection, an app using
`Responsive` can't broadcast one shared tree via
`Server::renderAll()`/`renderOn()`; it needs a small hand-written
per-connection render loop instead — see
[`responsive_example.cpp`](../examples/responsive_example.cpp).
