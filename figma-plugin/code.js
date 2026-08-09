// Lumina Widget Gallery -- draws every widget in project/include/lumina/widgets
// twice, once per lumina::style::Theme instance (dark = the struct's own
// field defaults in include/lumina/style/Theme.h; light = the second
// palette this project's demo used to switch to at runtime), so a designer
// can see the real default color palette applied to each widget in both
// modes without running the C++ server at all.
//
// This is a DESIGN pass, not a literal render: Lumina's actual HTML output
// leans on plain, unstyled browser chrome for anything it doesn't
// explicitly style (see Button.h -- a bare Button() carries no background
// of its own), and reproducing that flat/native look here would just be a
// copy of www/index.html's current CSS, not a mockup worth looking at. So
// every widget below is drawn as its own elevated "component card" --
// theme colors, but with real hierarchy (a neutral canvas tile the actual
// control floats on top of, with a shadow), gradient fills on the
// interactive/hero elements, and generous corner radii -- the way a real
// design-system Figma file presents a component gallery, not the way a
// browser renders a plain <button>. lumina::style::presets::control()/
// surface() (src/style/Presets.cpp) still supplied the *color* choices
// (surface background, borderColor border) -- only the presentation
// (elevation, gradients, spacing) is this file's own design decision.
//
// Runs in Figma's plugin sandbox (no DOM, no Node -- just the `figma`
// global and a restricted JS runtime), which is why it's plain ES2017-ish
// JS with no imports/build step: "Import plugin from manifest" needs
// nothing more than this file and manifest.json/ui.html sitting next to
// each other.

// ---------------------------------------------------------------------------
// Theme palettes -- everything except `primary` is copied by value from the
// two places in this repo that actually define these colors:
//   DARK  -- include/lumina/style/Theme.h's own field defaults (Theme{}'s
//            values are the framework's default/dark palette).
//   LIGHT -- the second Theme this project's demo built at runtime to
//            prove theming was actually switchable (its exact rgb() calls
//            are preserved here unchanged).
// `primary` is the one deliberate departure from Theme.h's actual value
// (an amber, #EEAE5C/#A8721F) -- swapped for a toolkit-blue reminiscent of
// JavaFX's Modena accent / Qt's classic Fusion-style highlight, at the
// request of whoever's reading these mockups. This is a mockup-only
// styling choice, not a claim that Theme.h itself uses blue -- if Lumina's
// actual default accent ever changes, that's a Theme.h edit, independent
// of this file.
// ---------------------------------------------------------------------------
const DARK_THEME = {
  name: "Dark",
  primary: "#4C8DFF",
  background: "#12161A",
  surface: "#1C2126",
  text: "#E9EBE6",
  textMuted: "#A7AFA6",
  borderColor: "#3A4048",
  success: "#5CB85C",
  warning: "#E0C04A",
  danger: "#E05A5A",
  info: "#5A9CE0",
};

const LIGHT_THEME = {
  name: "Light",
  primary: "#1565C0",
  background: "#F4F3F0",
  surface: "#FFFFFF",
  text: "#1A1C1A",
  textMuted: "#5A605C",
  borderColor: "#D8D6D0",
  success: "#2E7D32",
  warning: "#8A6D1A",
  danger: "#C62828",
  info: "#1A568A",
};

// ---------------------------------------------------------------------------
// Color helpers -- mixHex is the only primitive; lighten/darken/gradientFill
// all build on it, since the only colors this file has to work with are the
// hex strings on the Theme objects above (no lumina::style::Color at hand
// inside a Figma sandbox).
// ---------------------------------------------------------------------------
function hexToRgb(hex) {
  const clean = hex.replace("#", "");
  return {
    r: parseInt(clean.substring(0, 2), 16) / 255,
    g: parseInt(clean.substring(2, 4), 16) / 255,
    b: parseInt(clean.substring(4, 6), 16) / 255,
  };
}

function mixHex(hexA, hexB, t) {
  const a = hexToRgb(hexA), b = hexToRgb(hexB);
  const lerp = (x, y) => x + (y - x) * t;
  const toByte = (v) => Math.round(Math.max(0, Math.min(1, v)) * 255).toString(16).padStart(2, "0");
  return "#" + toByte(lerp(a.r, b.r)) + toByte(lerp(a.g, b.g)) + toByte(lerp(a.b, b.b));
}

const lighten = (hex, amt) => mixHex(hex, "#FFFFFF", amt);
const darken = (hex, amt) => mixHex(hex, "#000000", amt);

function solidFill(hex, opacity) {
  const fill = { type: "SOLID", color: hexToRgb(hex) };
  if (opacity !== undefined) fill.opacity = opacity;
  return fill;
}

// A left-to-right two-stop gradient -- used on every "hero" interactive
// shape (buttons, active tab underline, filled track portions, switch-on
// state) so the accent color reads as a real material rather than a flat
// swatch. `[[1,0,0],[0,1,0]]` is Figma's identity gradient transform,
// which for GRADIENT_LINEAR maps to a plain horizontal sweep.
function gradientFill(hexFrom, hexTo, opacity) {
  const stop = (hex, position) => {
    const rgb = hexToRgb(hex);
    return { position, color: { r: rgb.r, g: rgb.g, b: rgb.b, a: opacity === undefined ? 1 : opacity } };
  };
  return {
    type: "GRADIENT_LINEAR",
    gradientTransform: [[1, 0, 0], [0, 1, 0]],
    gradientStops: [stop(hexFrom, 0), stop(hexTo, 1)],
  };
}

function dropShadow(opacity, y, blur) {
  return {
    type: "DROP_SHADOW",
    color: { r: 0, g: 0, b: 0, a: opacity === undefined ? 0.28 : opacity },
    offset: { x: 0, y: y === undefined ? 8 : y },
    radius: blur === undefined ? 20 : blur,
    spread: 0,
    visible: true,
    blendMode: "NORMAL",
  };
}

// ---------------------------------------------------------------------------
// Layout constants. Widgets are grouped into named categories (see
// CATEGORIES below) rather than one flat undifferentiated grid -- reads
// like an actual design-system page with sections, not a spec sheet.
// ---------------------------------------------------------------------------
const COLS = 5;
const TILE_W = 232;
const TILE_H = 168;
const TILE_GAP = 24;
const SECTION_GAP = 56;
const FRAME_PADDING = 64;
const HEADER_H = 140;
const TILE_LABEL_H = 24;
// macOS System Settings-style continuous corner radius: big, soft, uniform
// across every card/tile in the gallery -- the whole "round corners system
// like mac native" ask is mostly this one number and its smaller siblings
// below (SURFACE_RADIUS on inputs/panels, PILL on capsule controls).
const TILE_RADIUS = 26;
const SURFACE_RADIUS = 11;
const PANEL_RADIUS = 16;

let fontsLoaded = false;
async function ensureFonts() {
  if (fontsLoaded) return;
  await Promise.all([
    figma.loadFontAsync({ family: "Inter", style: "Regular" }),
    figma.loadFontAsync({ family: "Inter", style: "Medium" }),
    figma.loadFontAsync({ family: "Inter", style: "Bold" }),
  ]);
  fontsLoaded = true;
}

function makeRect(w, h, fill, opts) {
  opts = opts || {};
  const rect = figma.createRectangle();
  rect.resize(w, h);
  rect.fills = fill ? [fill] : [];
  if (opts.cornerRadius !== undefined) rect.cornerRadius = opts.cornerRadius;
  if (opts.strokeHex) {
    rect.strokes = [solidFill(opts.strokeHex, opts.strokeOpacity)];
    rect.strokeWeight = opts.strokeWeight || 1;
  }
  if (opts.shadow) rect.effects = [opts.shadow];
  return rect;
}

function makeEllipse(w, h, fill, opts) {
  opts = opts || {};
  const ellipse = figma.createEllipse();
  ellipse.resize(w, h);
  ellipse.fills = fill ? [fill] : [];
  if (opts.strokeHex) {
    ellipse.strokes = [solidFill(opts.strokeHex, opts.strokeOpacity)];
    ellipse.strokeWeight = opts.strokeWeight || 1;
  }
  if (opts.arcData) ellipse.arcData = opts.arcData;
  if (opts.shadow) ellipse.effects = [opts.shadow];
  return ellipse;
}

function makeLine(w, colorHex, weight, opacity) {
  const line = figma.createLine();
  line.resize(w, 0);
  line.strokes = [solidFill(colorHex, opacity)];
  line.strokeWeight = weight || 1;
  return line;
}

function makeText(str, colorHex, opts) {
  opts = opts || {};
  const t = figma.createText();
  const weight = opts.bold ? "Bold" : opts.medium ? "Medium" : "Regular";
  t.fontName = { family: "Inter", style: weight };
  t.fontSize = opts.size || 13;
  t.characters = str;
  t.fills = [solidFill(colorHex, opts.opacity)];
  if (opts.tracking) t.letterSpacing = { value: opts.tracking, unit: "PIXELS" };
  if (opts.width) {
    t.textAutoResize = "HEIGHT";
    t.resize(opts.width, t.height);
  }
  if (opts.align) t.textAlignHorizontal = opts.align;
  return t;
}

function place(parent, node, x, y) {
  parent.appendChild(node);
  node.x = x;
  node.y = y;
  return node;
}

// One elevated "component card": a neutral canvas tile (a shade off the
// page background, NOT theme.surface -- see this file's own header
// comment for why that distinction is what gives each mockup real
// hierarchy) with a soft shadow and an uppercase, letter-spaced label
// pinned to its top-left. The returned frame is where each widget's own
// draw() adds its actual shape, positioned relative to (0,0) at the
// tile's own top-left, below the label.
function makeTile(parent, x, y, title, theme) {
  const tileColor = theme.name === "Dark" ? lighten(theme.background, 0.06) : darken(theme.background, 0.025);
  const tile = makeRect(TILE_W, TILE_H, solidFill(tileColor), {
    cornerRadius: TILE_RADIUS,
    strokeHex: theme.borderColor,
    strokeOpacity: 0.5,
    strokeWeight: 1,
    shadow: dropShadow(theme.name === "Dark" ? 0.35 : 0.1, 10, 24),
  });
  place(parent, tile, x, y);

  place(parent, makeText(title.toUpperCase(), theme.textMuted, { medium: true, size: 10, tracking: 1.4 }), x + 18, y + 16);

  const content = figma.createFrame();
  content.resize(TILE_W - 32, TILE_H - TILE_LABEL_H - 16);
  content.fills = [];
  content.clipsContent = false;
  place(parent, content, x + 16, y + TILE_LABEL_H + 16);
  return content;
}

// ---------------------------------------------------------------------------
// Per-widget drawers. Every "surface" shape (inputs, panels, chips) gets
// theme.surface + a borderColor stroke -- reading clearly against the
// duller canvas tile behind it -- while every hero/interactive element
// (buttons, filled tracks, the active tab, switch-on state) gets a
// primary gradient instead of a flat fill, so the accent color actually
// reads as "the shiny bit" rather than one more solid swatch among many.
// ---------------------------------------------------------------------------
const W = TILE_W - 32; // content width available to every drawer
const H = TILE_H - TILE_LABEL_H - 16; // content height available

function surfaceShape(content, theme, w, h, x, y, radius) {
  return place(content, makeRect(w, h, solidFill(theme.surface), {
    cornerRadius: radius === undefined ? SURFACE_RADIUS : radius,
    strokeHex: theme.borderColor,
    strokeWeight: 1,
  }), x, y);
}

// Full-capsule by default (radius = height / 2) -- macOS's own primary
// "Continue"/"Done" buttons are pill-shaped, not squared-off rectangles;
// pass an explicit `radius` only for a hero element that genuinely needs a
// smaller one (e.g. Dialog's inline OK button still reads better slightly
// squared than a giant pill at that size).
function heroShape(content, theme, w, h, x, y, radius) {
  return place(content, makeRect(w, h, gradientFill(theme.primary, lighten(theme.primary, 0.28)), {
    cornerRadius: radius === undefined ? h / 2 : radius,
    shadow: dropShadow(0.32, 6, 14),
  }), x, y);
}

const WIDGET_DRAWERS = {
  Button(content, theme) {
    const w = 132, h = 40;
    const btn = heroShape(content, theme, w, h, (W - w) / 2, (H - h) / 2);
    const label = makeText("Increment", darken(theme.background, 0), { bold: true, size: 13, opacity: 0.92 });
    place(content, label, btn.x + (w - label.width) / 2, btn.y + (h - label.height) / 2);
  },
  Link(content, theme) {
    const t = makeText("Read the docs →", theme.primary, { bold: true, size: 14 });
    place(content, t, (W - t.width) / 2, H / 2 - 8);
  },
  Tooltip(content, theme) {
    const bubbleW = W - 12;
    const bubble = place(content, makeRect(bubbleW, 28, solidFill(theme.text), { cornerRadius: 8, shadow: dropShadow(0.2, 4, 10) }), 6, 6);
    place(content, makeText("Click to increment the counter", theme.background, { size: 10, width: bubbleW - 16, medium: true }), bubble.x + 8, bubble.y + 8);
    const btnW = 104, btnH = 34;
    const btn = heroShape(content, theme, btnW, btnH, (W - btnW) / 2, H - btnH - 4);
    place(content, makeText("Increment", theme.background, { bold: true, size: 11 }), btn.x + (btnW - 58) / 2, btn.y + 10);
  },

  // macOS segmented control (System Settings' own tab switcher, Safari's
  // tab-style pickers), not a web-style underline -- a rounded-capsule
  // track with a smaller floating pill riding on top of the active
  // segment, rather than a line under some text.
  Tabs(content, theme) {
    const segments = ["Overview", "Settings", "About"];
    const w = W, h = 34;
    place(content, makeRect(w, h, solidFill(theme.surface), {
      cornerRadius: h / 2,
      strokeHex: theme.borderColor,
      strokeWeight: 1,
    }), 0, 0);

    const segW = w / segments.length;
    const inset = 3;
    place(content, makeRect(segW - inset * 2, h - inset * 2, gradientFill(theme.primary, lighten(theme.primary, 0.3)), {
      cornerRadius: (h - inset * 2) / 2,
      shadow: dropShadow(0.25, 3, 8),
    }), inset, inset);

    segments.forEach((label, i) => {
      const t = makeText(label, i === 0 ? theme.background : theme.textMuted, { size: 11, bold: i === 0, medium: i !== 0 });
      place(content, t, i * segW + (segW - t.width) / 2, (h - t.height) / 2);
    });
    place(content, makeText("Server-authoritative reactive core.", theme.textMuted, { size: 11, width: w }), 0, h + 14);
  },
  Expansion(content, theme) {
    const w = W, h = 42;
    const header = surfaceShape(content, theme, w, h, 0, (H - h) / 2 - 14, SURFACE_RADIUS);
    place(content, makeText("What's inside?", theme.text, { size: 12, medium: true }), header.x + 14, header.y + (h - 15) / 2);
    place(content, makeText("⌄", theme.primary, { bold: true, size: 15 }), header.x + w - 26, header.y + (h - 15) / 2);
    place(content, makeText("Every render is a full rebuild.", theme.textMuted, { size: 10, width: w - 24 }), header.x + 14, header.y + h + 8);
  },
  Menu(content, theme) {
    const trigger = heroShape(content, theme, 96, 34, 0, 0);
    place(content, makeText("Actions ▾", theme.background, { bold: true, size: 12 }), trigger.x + 14, trigger.y + 9);

    const panelW = 118, panelH = 62;
    const panel = surfaceShape(content, theme, panelW, panelH, 0, 34 + 10, PANEL_RADIUS);
    panel.effects = [dropShadow(0.18, 6, 16)];
    place(content, makeText("Save", theme.text, { size: 12, medium: true }), panel.x + 12, panel.y + 10);
    place(content, makeLine(panelW, theme.borderColor, 1, 0.6), panel.x, panel.y + 31);
    place(content, makeText("Delete", theme.danger, { size: 12, medium: true }), panel.x + 12, panel.y + 40);
  },

  Picker(content, theme) {
    const w = W, h = 40;
    const box = surfaceShape(content, theme, w, h, 0, (H - h) / 2, SURFACE_RADIUS);
    place(content, makeText("Mode A", theme.text, { size: 13 }), box.x + 14, box.y + (h - 15) / 2);
    place(content, makeText("▾", theme.primary, { bold: true, size: 13 }), box.x + w - 24, box.y + (h - 13) / 2);
  },
  RadioGroup(content, theme) {
    const options = [["Basic", true], ["Pro", false], ["Enterprise", false]];
    options.forEach((opt, i) => {
      const y = i * 28;
      const size = 18;
      place(content, makeEllipse(size, size, solidFill(theme.surface), { strokeHex: opt[1] ? theme.primary : theme.borderColor, strokeWeight: 1.5 }), 0, y);
      if (opt[1]) place(content, makeEllipse(9, 9, gradientFill(theme.primary, lighten(theme.primary, 0.3))), 4.5, y + 4.5);
      place(content, makeText(opt[0], theme.text, { size: 12, medium: opt[1] }), size + 12, y + 2);
    });
  },
  Chip(content, theme) {
    const chips = [["Design", true], ["Engineering", false]];
    let x = 0;
    chips.forEach(([label, active], i) => {
      const h = 30;
      const fill = active ? gradientFill(theme.primary, lighten(theme.primary, 0.3)) : solidFill(theme.surface);
      const pillW = label.length * 6.5 + 40;
      const pill = place(content, makeRect(pillW, h, fill, active ? { cornerRadius: h / 2, shadow: dropShadow(0.22, 4, 10) } : { cornerRadius: h / 2, strokeHex: theme.borderColor, strokeWeight: 1 }), x, i * 38);
      place(content, makeText(label, active ? theme.background : theme.text, { size: 12, medium: true }), pill.x + 14, pill.y + (h - 14) / 2);
      place(content, makeText("×", active ? theme.background : theme.textMuted, { size: 14, bold: true }), pill.x + pillW - 22, pill.y + (h - 15) / 2);
    });
  },
  Checkbox(content, theme) {
    const size = 20, y = 0;
    place(content, makeRect(size, size, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 7, shadow: dropShadow(0.2, 3, 8) }), 0, y);
    place(content, makeText("✓", theme.background, { bold: true, size: 13 }), 4.5, y + 2);
    place(content, makeText("Subscribe to updates", theme.text, { size: 12 }), size + 12, y + 3);

    place(content, makeRect(size, size, solidFill(theme.surface), { cornerRadius: 7, strokeHex: theme.borderColor, strokeWeight: 1.5 }), 0, y + 34);
    place(content, makeText("Notify me weekly", theme.textMuted, { size: 12 }), size + 12, y + 37);
  },
  Switch(content, theme) {
    const w = 46, h = 26, y = 0;
    place(content, makeRect(w, h, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: h / 2, shadow: dropShadow(0.22, 3, 8) }), 0, y);
    place(content, makeEllipse(20, 20, solidFill("#FFFFFF")), w - 20 - 3, y + 3);
    place(content, makeText("Notifications", theme.text, { size: 12, medium: true }), w + 14, y + 6);

    place(content, makeRect(w, h, solidFill(theme.borderColor), { cornerRadius: h / 2 }), 0, y + 38);
    place(content, makeEllipse(20, 20, solidFill(theme.surface)), 3, y + 41);
    place(content, makeText("Sound effects", theme.textMuted, { size: 12 }), w + 14, y + 44);
  },

  TextInput(content, theme) {
    const w = W, h = 40;
    const box = surfaceShape(content, theme, w, h, 0, 0, SURFACE_RADIUS);
    box.strokes = [solidFill(theme.primary, 0.7)];
    box.strokeWeight = 1.5;
    place(content, makeText("Ada Lovelace", theme.text, { size: 12 }), box.x + 14, box.y + (h - 14) / 2);
    place(content, makeRect(1.5, 16, solidFill(theme.primary)), box.x + 14 + 74, box.y + (h - 16) / 2);
    place(content, makeText("Name", theme.textMuted, { medium: true, size: 10, tracking: 0.6 }), 0, h + 8);
  },
  TextArea(content, theme) {
    const w = W, h = H;
    const box = surfaceShape(content, theme, w, h, 0, 0, PANEL_RADIUS);
    place(content, makeText("Every widget on this page is plain C++", theme.text, { size: 11, width: w - 24 }), box.x + 14, box.y + 12);
    place(content, makeText("describing a tree...", theme.textMuted, { size: 11, width: w - 24 }), box.x + 14, box.y + 30);
    for (let i = 0; i < 2; i++) place(content, makeLine(w - 24, theme.borderColor, 1, 0.4), box.x + 14, box.y + h - 20 + i * 8);
  },
  NumberInput(content, theme) {
    const w = 116, h = 40;
    const box = surfaceShape(content, theme, w, h, 0, (H - h) / 2, SURFACE_RADIUS);
    place(content, makeText("3", theme.text, { size: 14, bold: true }), box.x + 16, box.y + (h - 16) / 2);
    const stepper = place(content, makeRect(28, h, solidFill(theme.background), { cornerRadius: 0 }), box.x + w - 28, box.y);
    place(content, makeLine(28, theme.borderColor, 1, 0.6), stepper.x, stepper.y + h / 2);
    place(content, makeText("⌃", theme.primary, { bold: true, size: 10 }), stepper.x + 9, stepper.y + 5);
    place(content, makeText("⌄", theme.primary, { bold: true, size: 10 }), stepper.x + 9, stepper.y + h - 15);
  },
  Slider(content, theme) {
    const w = W, y = 6, fill = w * 0.62;
    place(content, makeRect(w, 6, solidFill(theme.borderColor), { cornerRadius: 3 }), 0, y);
    place(content, makeRect(fill, 6, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 3 }), 0, y);
    place(content, makeEllipse(18, 18, solidFill("#FFFFFF"), { shadow: dropShadow(0.3, 3, 8) }), fill - 9, y - 6);
    place(content, makeText("Volume", theme.textMuted, { medium: true, size: 10, tracking: 0.6 }), 0, y + 24);
    place(content, makeText("62", theme.text, { bold: true, size: 12 }), w - 20, y + 24);
  },

  Avatar(content, theme) {
    const size = 52;
    const circle = place(content, makeEllipse(size, size, gradientFill(theme.primary, lighten(theme.primary, 0.35)), { shadow: dropShadow(0.25, 5, 12) }), 0, (H - size) / 2 - 12);
    const initials = makeText("AL", theme.background, { bold: true, size: 17 });
    place(content, initials, circle.x + (size - initials.width) / 2, circle.y + (size - initials.height) / 2);
    place(content, makeText("Ada Lovelace", theme.text, { size: 12, medium: true }), 0, circle.y + size + 10);
  },
  Badge(content, theme) {
    const h = 24;
    const pill = place(content, makeRect(76, h, gradientFill(theme.danger, lighten(theme.danger, 0.25)), { cornerRadius: h / 2, shadow: dropShadow(0.22, 3, 8) }), 0, 0);
    const label = makeText("● Unread", theme.background, { bold: true, size: 11 });
    place(content, label, pill.x + (pill.width - label.width) / 2, pill.y + (h - label.height) / 2);
    place(content, makeRect(70, h, solidFill(theme.surface), { cornerRadius: h / 2, strokeHex: theme.borderColor, strokeWeight: 1 }), 0, h + 12);
    place(content, makeText("Read", theme.textMuted, { size: 11, medium: true }), 22, h + 12 + 5);
  },
  ProgressBar(content, theme) {
    const w = W, h = 10, y = H / 2 - 20;
    place(content, makeRect(w, h, solidFill(theme.borderColor), { cornerRadius: h / 2 }), 0, y);
    place(content, makeRect(w * 0.3, h, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: h / 2, shadow: dropShadow(0.2, 2, 6) }), 0, y);
    place(content, makeText("30%", theme.text, { bold: true, size: 16 }), 0, y + h + 14);
    place(content, makeText("SYNC PROGRESS", theme.textMuted, { medium: true, size: 9, tracking: 1.2 }), 0, y + h + 38);
  },
  Spinner(content, theme) {
    const size = 34;
    place(content, makeEllipse(size, size, null, { strokeHex: theme.borderColor, strokeWeight: 3.5 }), 0, (H - size) / 2 - 10);
    const arc = makeEllipse(size, size, gradientFill(theme.primary, lighten(theme.primary, 0.3)), {
      arcData: { startingAngle: -Math.PI / 2, endingAngle: Math.PI * 0.9, innerRadius: 0.8 },
    });
    place(content, arc, 0, (H - size) / 2 - 10);
    place(content, makeText("Loading…", theme.textMuted, { size: 11, medium: true }), 0, (H - size) / 2 - 10 + size + 12);
  },
  Dialog(content, theme) {
    const w = W, h = H;
    const panel = place(content, makeRect(w, h, solidFill(theme.surface), { cornerRadius: PANEL_RADIUS, strokeHex: theme.borderColor, strokeWeight: 1, shadow: dropShadow(0.3, 12, 26) }), 0, 0);
    place(content, makeRect(w, 4, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 0 }), panel.x, panel.y);
    place(content, makeText("About Lumina", theme.text, { bold: true, size: 14 }), panel.x + 16, panel.y + 18);
    place(content, makeText("Server-authoritative reactive UI.", theme.textMuted, { size: 11, width: w - 32 }), panel.x + 16, panel.y + 42);
    place(content, makeText("×", theme.textMuted, { size: 16, bold: true }), panel.x + w - 26, panel.y + 14);
    const btn = heroShape(content, theme, 64, 28, panel.x + w - 76, panel.y + h - 40);
    place(content, makeText("OK", theme.background, { bold: true, size: 11 }), btn.x + 24, btn.y + 8);
  },

  Image(content, theme) {
    const w = W, h = H;
    const box = place(content, makeRect(w, h, gradientFill(darken(theme.surface, 0.1), theme.surface), { cornerRadius: PANEL_RADIUS, strokeHex: theme.borderColor, strokeWeight: 1 }), 0, 0);
    const icon = makeText("◭", theme.primary, { size: 30 });
    place(content, icon, box.x + (w - icon.width) / 2, box.y + (h - icon.height) / 2 - 8);
    place(content, makeText("cover.jpg", theme.textMuted, { size: 10, medium: true }), box.x + 12, box.y + h - 22);
  },
  Label(content, theme) {
    place(content, makeText("Hello!", theme.textMuted, { size: 11, medium: true, tracking: 0.6 }), 0, 4);
    place(content, makeText("Lumina is server-authoritative.", theme.text, { size: 16, bold: true, width: W }), 0, 22);
  },
  Divider(content, theme) {
    place(content, makeText("Section A", theme.textMuted, { size: 11, medium: true }), 0, H / 2 - 22);
    place(content, makeLine(W, theme.borderColor, 1, 0.7), 0, H / 2);
    place(content, makeText("Section B", theme.textMuted, { size: 11, medium: true }), 0, H / 2 + 10);
  },
  Table(content, theme) {
    const w = W, h = H, rowH = h / 3;
    const panel = place(content, makeRect(w, h, solidFill(theme.surface), { cornerRadius: PANEL_RADIUS, strokeHex: theme.borderColor, strokeWeight: 1 }), 0, 0);
    ["#", "Name"].forEach((c, i) => place(content, makeText(c, theme.primary, { bold: true, size: 10, tracking: 0.8 }), panel.x + 14 + i * (w / 2 - 10), panel.y + 10));
    place(content, makeLine(w, theme.borderColor, 1, 0.6), panel.x, panel.y + rowH);
    [["1", "Alice"], ["2", "Bob"]].forEach((r, i) => {
      const rowY = panel.y + rowH * (i + 1);
      r.forEach((cell, c) => place(content, makeText(cell, theme.text, { size: 12 }), panel.x + 14 + c * (w / 2 - 10), rowY + (rowH - 12) / 2));
      if (i > 0) place(content, makeLine(w, theme.borderColor, 1, 0.6), panel.x, rowY);
    });
  },
  ListView(content, theme) {
    const w = W, h = H, rowH = h / 3;
    const panel = place(content, makeRect(w, h, solidFill(theme.surface), { cornerRadius: PANEL_RADIUS, strokeHex: theme.borderColor, strokeWeight: 1 }), 0, 0);
    for (let i = 0; i < 3; i++) {
      if (i === 1) place(content, makeRect(w, rowH, solidFill(theme.primary, 0.1)), panel.x, panel.y + i * rowH);
      place(content, makeText("Item #" + (i * 67), theme.text, { size: 12 }), panel.x + 14, panel.y + i * rowH + (rowH - 13) / 2);
      if (i > 0) place(content, makeLine(w, theme.borderColor, 1, 0.5), panel.x, panel.y + i * rowH);
    }
    place(content, makeRect(3, h * 0.35, solidFill(theme.primary), { cornerRadius: 2 }), panel.x + w - 6, panel.y + 6);
  },
};

// ---------------------------------------------------------------------------
// Composed "example screens" -- everything above draws one widget in
// isolation, which proves each component's own default styling but not
// that they combine into anything real. These two panels use the exact
// same building blocks (surfaceShape/heroShape, theme colors, elevation,
// macOS-style radii) to assemble a realistic screen out of several widgets
// at once -- the same relationship a component-library doc site has
// between its "Button" page and its "Examples"/"Recipes" page. Drawn once
// per theme, right after the last category, in both DARK_THEME and
// LIGHT_THEME frames.
// ---------------------------------------------------------------------------
const EXAMPLE_W = 340;
const EXAMPLE_H = 480;
const EXAMPLE_GAP = 32;

// The outer elevated panel every example screen sits inside -- theme.surface
// (not the tile's neutral canvas color; this IS the "card" a real screen
// would show, not a spec-sheet tile around one), with the same shadow/
// stroke treatment as Dialog's own panel. Returns the inner content frame
// example drawers add their own shapes to, same contract as makeTile().
function exampleCard(parent, theme, x, y) {
  place(parent, makeRect(EXAMPLE_W, EXAMPLE_H, solidFill(theme.surface), {
    cornerRadius: TILE_RADIUS,
    strokeHex: theme.borderColor,
    strokeOpacity: 0.6,
    strokeWeight: 1,
    shadow: dropShadow(theme.name === "Dark" ? 0.4 : 0.12, 14, 32),
  }), x, y);

  const content = figma.createFrame();
  content.resize(EXAMPLE_W - 48, EXAMPLE_H - 48);
  content.fills = [];
  content.clipsContent = false;
  place(parent, content, x + 24, y + 24);
  return content;
}

// A labeled text field -- label above a TextInput-style surface box --
// factored out because the sign-in example needs two of these in a row and
// repeating both shapes inline would obscure the actual layout logic.
// Returns the y position immediately below the field, so callers can chain
// `y = fieldRow(...)` down the panel without hand-tracking offsets.
function fieldRow(content, theme, label, value, y, w) {
  place(content, makeText(label.toUpperCase(), theme.textMuted, { medium: true, size: 10, tracking: 0.6 }), 0, y);
  const box = surfaceShape(content, theme, w, 40, 0, y + 16, SURFACE_RADIUS);
  place(content, makeText(value, theme.text, { size: 13 }), box.x + 14, box.y + 13);
  return y + 16 + 40;
}

// Example 1: a sign-in card -- Avatar (as a logo mark), two fieldRow()s,
// a Checkbox + Link on one line, a full-width hero Button, and a divider
// with centered "or continue with" text breaking through it (the small
// surface-colored rect behind the label is what makes the line look like
// it passes *behind* the text instead of through it).
function drawSignInExample(parent, theme, x, y) {
  const content = exampleCard(parent, theme, x, y);
  const w = EXAMPLE_W - 48;

  const avatar = place(content, makeEllipse(44, 44, gradientFill(theme.primary, lighten(theme.primary, 0.35)), { shadow: dropShadow(0.25, 5, 12) }), 0, 0);
  place(content, makeText("L", theme.background, { bold: true, size: 18 }), avatar.x + 15, avatar.y + 10);
  place(content, makeText("Welcome back", theme.text, { bold: true, size: 20 }), 56, 4);
  place(content, makeText("Sign in to your Lumina account", theme.textMuted, { size: 12 }), 56, 30);

  let cy = 68;
  cy = fieldRow(content, theme, "Email", "ada@lumina.dev", cy, w) + 20;
  cy = fieldRow(content, theme, "Password", "••••••••••", cy, w) + 20;

  const boxSize = 18;
  place(content, makeRect(boxSize, boxSize, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 6 }), 0, cy);
  place(content, makeText("✓", theme.background, { bold: true, size: 12 }), 4, cy + 2);
  place(content, makeText("Remember me", theme.text, { size: 12 }), boxSize + 10, cy + 2);
  const forgot = makeText("Forgot password?", theme.primary, { bold: true, size: 12 });
  place(content, forgot, w - forgot.width, cy + 2);
  cy += 40;

  const btn = heroShape(content, theme, w, 44, 0, cy);
  const btnLabel = makeText("Sign In", theme.background, { bold: true, size: 14 });
  place(content, btnLabel, btn.x + (w - btnLabel.width) / 2, btn.y + (44 - btnLabel.height) / 2);
  cy += 44 + 24;

  place(content, makeLine(w, theme.borderColor, 1, 0.6), 0, cy);
  const orText = makeText("or continue with", theme.textMuted, { size: 10, medium: true });
  place(content, makeRect(orText.width + 16, 18, solidFill(theme.surface)), (w - orText.width) / 2 - 8, cy - 9);
  place(content, orText, (w - orText.width) / 2, cy - 6);
}

// Example 2: a settings panel -- a Switch row helper (drawn inline, not
// added to WIDGET_DRAWERS, since it needs a fixed on/off state per row
// rather than the two-rows-one-on-one-off demo Switch's own tile draws), a
// Slider, a Divider, a two-option segmented Theme picker (the same
// macOS-segmented-control look Tabs' own tile uses) reflecting *this*
// frame's own theme.name as the selected segment, and a closing hero
// Button -- everything a real "Settings" screen would actually combine.
function drawSettingsExample(parent, theme, x, y) {
  const content = exampleCard(parent, theme, x, y);
  const w = EXAMPLE_W - 48;

  place(content, makeText("Settings", theme.text, { bold: true, size: 20 }), 0, 0);
  const badge = place(content, makeRect(44, 20, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 10 }), w - 44, 4);
  place(content, makeText("PRO", theme.background, { bold: true, size: 10 }), badge.x + 10, badge.y + 5);

  place(content, makeText("PREFERENCES", theme.primary, { bold: true, size: 10, tracking: 1.2 }), 0, 40);

  function switchRow(label, on, ry) {
    const sw = 40, sh = 22;
    place(content, makeText(label, theme.text, { size: 13 }), 0, ry + 3);
    const track = place(content, makeRect(sw, sh, on ? gradientFill(theme.primary, lighten(theme.primary, 0.3)) : solidFill(theme.borderColor), { cornerRadius: sh / 2 }), w - sw, ry);
    place(content, makeEllipse(16, 16, solidFill(on ? "#FFFFFF" : theme.surface)), track.x + (on ? sw - 19 : 3), track.y + 3);
  }
  switchRow("Notifications", true, 66);
  switchRow("Sound effects", false, 100);

  place(content, makeText("Volume", theme.textMuted, { medium: true, size: 10, tracking: 0.6 }), 0, 140);
  place(content, makeRect(w, 6, solidFill(theme.borderColor), { cornerRadius: 3 }), 0, 156);
  place(content, makeRect(w * 0.62, 6, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 3 }), 0, 156);
  place(content, makeEllipse(16, 16, solidFill("#FFFFFF"), { shadow: dropShadow(0.3, 2, 6) }), w * 0.62 - 8, 153);

  place(content, makeLine(w, theme.borderColor, 1, 0.5), 0, 190);
  place(content, makeText("THEME", theme.primary, { bold: true, size: 10, tracking: 1.2 }), 0, 208);

  const segW = w / 2, segH = 34;
  place(content, makeRect(w, segH, solidFill(theme.background), { cornerRadius: segH / 2, strokeHex: theme.borderColor, strokeWeight: 1 }), 0, 232);
  const isDark = theme.name === "Dark";
  place(content, makeRect(segW - 6, segH - 6, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: (segH - 6) / 2 }), isDark ? 3 : segW, 235);
  place(content, makeText("Dark", isDark ? theme.background : theme.textMuted, { size: 12, bold: isDark, medium: !isDark, align: "CENTER", width: segW }), 0, 249);
  place(content, makeText("Light", !isDark ? theme.background : theme.textMuted, { size: 12, bold: !isDark, medium: isDark, align: "CENTER", width: segW }), segW, 249);

  const btn = heroShape(content, theme, w, 44, 0, EXAMPLE_H - 48 - 44);
  const btnLabel = makeText("Save Changes", theme.background, { bold: true, size: 14 });
  place(content, btnLabel, btn.x + (w - btnLabel.width) / 2, btn.y + (44 - btnLabel.height) / 2);
}

// ---------------------------------------------------------------------------
// Category grouping -- reads like a real design-system page (sectioned,
// like Radix/Material's own component docs) instead of one undifferentiated
// grid of 25 identical-looking boxes.
// ---------------------------------------------------------------------------
const CATEGORIES = [
  { title: "Actions", widgets: ["Button", "Link", "Tooltip"] },
  { title: "Navigation & Disclosure", widgets: ["Tabs", "Expansion", "Menu"] },
  { title: "Selection", widgets: ["Picker", "RadioGroup", "Chip", "Checkbox", "Switch"] },
  { title: "Inputs", widgets: ["TextInput", "TextArea", "NumberInput", "Slider"] },
  { title: "Feedback & Status", widgets: ["Avatar", "Badge", "ProgressBar", "Spinner", "Dialog"] },
  { title: "Content & Display", widgets: ["Image", "Label", "Divider", "Table", "ListView"] },
];

function sectionHeight(count) {
  const rows = Math.ceil(count / COLS);
  return rows * TILE_H + (rows - 1) * TILE_GAP;
}

function buildThemeFrame(theme) {
  const gridW = COLS * TILE_W + (COLS - 1) * TILE_GAP;
  let totalContentH = 0;
  CATEGORIES.forEach((cat) => { totalContentH += sectionHeight(cat.widgets.length) + SECTION_GAP; });
  // Example Screens section: a section title (26px, same as every category
  // above) plus one row of example cards -- see drawSignInExample/
  // drawSettingsExample below. Two cards fit comfortably within gridW
  // (2*EXAMPLE_W + EXAMPLE_GAP = 712px, well under the 5-column grid's own
  // 1256px), so no extra frame width is needed, only height.
  totalContentH += 26 + EXAMPLE_H + SECTION_GAP;

  const frameW = gridW + FRAME_PADDING * 2;
  const frameH = HEADER_H + totalContentH + FRAME_PADDING;

  const frame = figma.createFrame();
  frame.name = "Lumina Widgets — " + theme.name;
  frame.resize(frameW, frameH);
  frame.fills = [solidFill(theme.background)];

  // A soft radial-style wash behind the header -- a big, low-opacity
  // gradient rounded rect -- purely decorative, gives the canvas some
  // depth instead of a flat single color from edge to edge.
  const wash = makeRect(frameW, HEADER_H + 60, gradientFill(theme.primary, theme.background, 0.14), { cornerRadius: 0 });
  place(frame, wash, 0, 0);

  const accent = place(frame, makeRect(6, 40, gradientFill(theme.primary, lighten(theme.primary, 0.3)), { cornerRadius: 3 }), FRAME_PADDING, 40);
  place(frame, makeText("Lumina Widgets", theme.text, { bold: true, size: 30 }), FRAME_PADDING + 20, 30);
  place(frame, makeText(theme.name + " mode — lumina::style::Theme palette, toolkit-blue accent", theme.textMuted, { size: 13, medium: true }), FRAME_PADDING + 20, 68);

  let y = HEADER_H;
  CATEGORIES.forEach((cat) => {
    place(frame, makeText(cat.title.toUpperCase(), theme.primary, { bold: true, size: 12, tracking: 1.6 }), FRAME_PADDING, y);
    const gridTop = y + 26;
    cat.widgets.forEach((name, i) => {
      const col = i % COLS;
      const row = Math.floor(i / COLS);
      const x = FRAME_PADDING + col * (TILE_W + TILE_GAP);
      const ty = gridTop + row * (TILE_H + TILE_GAP);
      const content = makeTile(frame, x, ty, name, theme);
      const drawer = WIDGET_DRAWERS[name];
      if (drawer) drawer(content, theme);
    });
    y = gridTop + sectionHeight(cat.widgets.length) + SECTION_GAP;
  });

  place(frame, makeText("EXAMPLE SCREENS", theme.primary, { bold: true, size: 12, tracking: 1.6 }), FRAME_PADDING, y);
  const exampleTop = y + 26;
  drawSignInExample(frame, theme, FRAME_PADDING, exampleTop);
  drawSettingsExample(frame, theme, FRAME_PADDING + EXAMPLE_W + EXAMPLE_GAP, exampleTop);

  return frame;
}

async function generate() {
  await ensureFonts();

  for (const node of [...figma.currentPage.children]) {
    if (node.type === "FRAME" && node.name.indexOf("Lumina Widgets — ") === 0) {
      node.remove();
    }
  }

  const darkFrame = buildThemeFrame(DARK_THEME);
  const lightFrame = buildThemeFrame(LIGHT_THEME);
  lightFrame.x = darkFrame.x + darkFrame.width + 100;

  figma.currentPage.appendChild(darkFrame);
  figma.currentPage.appendChild(lightFrame);
  figma.viewport.scrollAndZoomIntoView([darkFrame, lightFrame]);

  const widgetCount = CATEGORIES.reduce((sum, c) => sum + c.widgets.length, 0);
  figma.ui.postMessage({ type: "done", widgetCount });
}

figma.showUI(__html__, { width: 260, height: 190 });

figma.ui.onmessage = async (message) => {
  if (message.type !== "generate") return;
  try {
    await generate();
  } catch (error) {
    figma.ui.postMessage({ type: "error", message: error.message || String(error) });
  }
};
