# Lumina Widget Gallery (Figma plugin)

Draws every widget in [`include/lumina/widgets/`](../include/lumina/widgets/), grouped by category, once for
`lumina::style::Theme`'s dark defaults and once for its light variant — a full visual reference for how each
widget looks in both modes without running the C++ server.

Not a literal render of the app's HTML output (see `code.js`'s own header comment for why) — each widget is
drawn as its own elevated, macOS-style rounded card: a neutral canvas tile the actual control floats on top
of with a soft shadow, gradient fills on interactive elements, and big continuous corner radii, closer to how
a real design-system Figma file presents a component gallery than to a browser's plain form-control chrome.

## Running it

1. In the Figma desktop app: **Plugins → Development → Import plugin from manifest…**
2. Select `figma-plugin/manifest.json` in this repo.
3. Run it from **Plugins → Development → Lumina Widget Gallery**.
4. Click **Generate widget gallery**. Two frames appear on the current page: "Lumina Widgets — Dark" and
   "Lumina Widgets — Light" -- each one every widget's own tile, grouped by category, followed by an
   "Example Screens" section (a sign-in card and a settings panel) showing several widgets composed together.

Re-running the plugin removes any previous gallery frames it created before drawing fresh ones, so it's safe
to click Generate again after editing `code.js`.

## Files

| File | Purpose |
|---|---|
| `manifest.json` | Plugin manifest (name, entry points, editor type). |
| `code.js` | Plugin logic — theme palettes, drawing helpers, one drawer per widget, layout/category grouping. Runs in Figma's plugin sandbox (no build step, no imports). |
| `ui.html` | The plugin's one-button UI. |

## Keeping palettes in sync

`code.js`'s `DARK_THEME`/`LIGHT_THEME` objects are copied by value from [`include/lumina/style/Theme.h`](../include/lumina/style/Theme.h)
(dark) and this project's light-theme history (light) — with one deliberate exception: `primary` is a
toolkit-blue (`#4C8DFF` dark / `#1565C0` light), swapped in for these mockups in place of Theme.h's actual
amber (`#EEAE5C` dark / `#A8721F` light) to read closer to JavaFX/Qt's own accent color. If `Theme.h`'s
default field values ever change (primary included, if the framework's own accent ever moves off amber),
update `DARK_THEME`/`LIGHT_THEME` in `code.js` to match by hand — nothing enforces that link automatically,
since this plugin runs outside the C++ build entirely.
