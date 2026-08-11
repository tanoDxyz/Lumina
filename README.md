<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="assets/logo-light.svg">
    <img alt="Lumina" src="assets/logo-light.svg" width="360">
  </picture>
</p>

# Lumina

A reactive, server-authoritative web UI framework for C++23. All state lives on the server; the browser is a thin renderer that applies patches over a WebSocket. No JSX, no template DSL, no client-side framework — just a typed C++ API describing a widget tree, and a keyed diff engine that figures out what changed.

```cpp
lumina::widgets::Button incrementButton("inc-btn", "Increment");
incrementButton.style() = lumina::style::presets::control(theme);
incrementButton.onClick([&clickCount](const std::string&) {
    clickCount.update([](int v) { return v + 1; });
});
```

## Building

Two ways to get Lumina: pull it into your own project as a dependency
(**FetchContent**), or clone and build this repo directly (**from source**).
Both need the same prerequisites.

### Prerequisites

| Requirement | Notes |
|---|---|
| C++23 compiler | Needs `std::format`, concepts, and designated initializers — a recent Clang/AppleClang, GCC, or MSVC |
| CMake **4.3+** | `cmake_minimum_required(VERSION 4.3)` — CMake 4.x is recent, check `cmake --version` |
| [vcpkg](https://vcpkg.io) | Supplies the three dependencies below |

Lumina links `asio`, `unofficial-uwebsockets`, and `nlohmann_json` (plus
`Threads`, from your system). None are vendored — **you** provide them,
which in practice means vcpkg:

```bash
git clone https://github.com/microsoft/vcpkg
./vcpkg/bootstrap-vcpkg.sh          # Windows: .\vcpkg\bootstrap-vcpkg.bat
./vcpkg/vcpkg install asio nlohmann-json "uwebsockets[ssl]"
```

Notes on that command:
- **`uwebsockets[ssl]`** pulls in OpenSSL, enabling `Server<true>` (HTTPS/WSS).
  Plain `uwebsockets` works too — Lumina degrades to HTTP-only; see
  [SSL](#7-build-with-ssl).
- The vcpkg *port* is `nlohmann-json` (hyphen) but the CMake *package* is
  `nlohmann_json` (underscore). Same for `uwebsockets` → `unofficial-uwebsockets`.
- Building this repo's test suite additionally needs `catch2`.

Every `cmake` command below needs vcpkg's toolchain file so `find_package()`
can locate those. Note the path once — you'll reuse it:

```bash
-DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
```

### Method 1 — FetchContent (use Lumina in your project)

CMake clones Lumina at configure time and builds it as part of your project.
Nothing to install or vendor by hand.

**`CMakeLists.txt`:**

```cmake
cmake_minimum_required(VERSION 4.3)
project(my_app)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(lumina
    GIT_REPOSITORY https://github.com/tanoDxyz/Lumina.git
    GIT_TAG v0.1.0)
FetchContent_MakeAvailable(lumina)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE lumina::lumina)

# Server reads staticRoot/index.html at runtime (default staticRoot: "www").
# It is a real file, not embedded in the library -- copy it next to the
# binary from the fetched source tree. Same pattern Lumina uses internally.
add_custom_command(TARGET my_app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${lumina_SOURCE_DIR}/www $<TARGET_FILE_DIR:my_app>/www)
```

**Build and run:**

```bash
cmake -B build -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
cd build && ./my_app
```

Then open `http://127.0.0.1:8080`. See [Quick Start](#quick-start) for what
goes in `main.cpp`.

> **Run from the directory that contains `www/`.** `staticRoot` (default
> `"www"`) resolves against the *current working directory*, not the binary's
> location — so `./build/my_app` from the project root throws
> `staticRoot directory does not exist: www`. Either `cd build` first (above),
> or point it explicitly: `./build/my_app --static-root=build/www`.

What's happening under the hood, and the parts that trip people up:

- **`FetchContent_MakeAvailable`** clones into `build/_deps/lumina-src` and
  runs Lumina's own `CMakeLists.txt` via `add_subdirectory()`. The clone
  happens on the *first configure only*; later configures reuse it unless you
  delete `build/` or change `GIT_TAG`.
- **Lumina's `find_package()` calls run inside your configure**, using *your*
  toolchain file. This is why the vcpkg toolchain is required even though you
  never `find_package` anything yourself — omit it and configure fails on
  `Could not find asio` before your code is even compiled.
- **`examples/` and `tests/` are skipped automatically.** Lumina's
  `LUMINA_IS_TOP_LEVEL` check sees it isn't the top-level project, so you get
  the library target only — not 52 example binaries and a Catch2 suite.
- **Includes and dependencies are transitive.** `target_link_libraries(...
  lumina::lumina)` is the only line you need — `#include "lumina/net/Server.hpp"`
  resolves, and asio/uWebSockets/nlohmann_json/Threads propagate to your
  target, because Lumina declares them `PUBLIC`.
- **`www/` is the one manual step.** The library is compiled code; the client
  (`www/index.html` — WebSocket wiring, patch application, event delegation)
  is a runtime file `Server`'s constructor opens. Without the copy step above,
  construction throws `staticRoot/index.html` not found.
- **No config file needed.** `ConfigLoader::load()` reads
  `config/lumina.config.json` only if it exists (or `--config` is passed),
  otherwise built-in defaults apply: `0.0.0.0:8080`, plain HTTP, `info` logs.

Pin `GIT_TAG` to a release tag (`v0.1.0`) rather than `main` so your build is
reproducible.

### Method 2 — Build from source (this repo)

For running the examples, the test suite, or hacking on Lumina itself:

```bash
git clone https://github.com/tanoDxyz/Lumina.git
cd Lumina/project
cmake -B cmake-build-debug -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build cmake-build-debug -j 8
./cmake-build-debug/project
```

Note the `cd Lumina/project` — the CMake project root is `project/`, not the
repository root.

Building the top-level project gives you these targets:

| Target | What it is |
|---|---|
| `lumina` | The library itself (`lumina::lumina`) |
| `project` | Minimal demo: load config, construct a `Server`, run it |
| `lumina_example_*` | 52 standalone example servers — see [`examples/`](examples/) |
| `lumina_tests` | Catch2 suite (needs `catch2` installed) |

`./project` has no widgets of its own, so it serves an empty page on
`http://127.0.0.1:8080`. For the real tour — theme switching, a virtualized
5,000-row list, per-connection responsive layout, live connection tracking —
build an example instead:

```bash
cmake --build cmake-build-debug --target lumina_example_gallery
./cmake-build-debug/examples/lumina_example_gallery --port=8090
```

Run the test suite with:

```bash
cmake --build cmake-build-debug --target lumina_tests
./cmake-build-debug/tests/lumina_tests    # or: ctest --test-dir cmake-build-debug
```

**CLion:** put the toolchain flag in Settings → Build, Execution, Deployment →
CMake → *CMake options*, then reload the CMake project. Works the same for
either method.

## Why this exists

Most "reactive" UI in C++ means embedding a browser engine or hand-rolling JSON over a socket. Lumina takes the [Phoenix LiveView](https://hexdocs.pm/phoenix_live_view) / server-rendered approach instead: the C++ side owns all application state and decides what the UI looks like; HTML/CSS is the render target because the browser already has a correct, fast, universally-supported layout engine — there's no reason to reimplement one. What Lumina actually builds is the part that *is* worth building in C++: a typed widget/style API, a reactive core, and a diff/patch pipeline that keeps network and DOM churn proportional to what actually changed, not to page size.

## How it works

```
State<T> mutation
      │
      ▼
subscriber fires → rebuild the widget tree (plain C++ function calls)
      │
      ▼
diffTrees(previous, new) → a keyed VNode diff (React/Flutter-style)
      │
      ▼
a handful of PatchOps (SetOutput, AddChild, RemoveChild, SetStyle, SetValue, SetAttributes)
      │
      ▼
one WebSocket message → the client applies each patch directly, no vdom of its own
```

Every node is addressed by a stable id, not tree position, so reordering, adding, or removing children produces exactly the patches needed for that change — nothing else gets touched. A few extra tricks keep specific classes of UI state from ever being clobbered by an unrelated re-render:

- **A container's own style and attributes** patch independently of its children (`SetStyleOp`/`SetAttributesOp`) — a theme switch can repaint a card's background without touching anything inside it.
- **Form controls** (`TextInput`, `Slider`, ...) never get replaced outright — their value patches via `.value =`, so focus, cursor position, and in-progress keystrokes survive a re-render triggered by something else on the page.
- **`ListView`** is virtualized: however many rows exist, only the visible ones (plus a small overscan buffer) are ever built, diffed, or sent — DOM node count and render cost are flat in list size, not linear.

Every interactive widget also has an optional `.on(eventName, handler)` (plus a convenience alias — `.onClick()`, `.onChange()`) that registers directly against that widget's own id, in place of a separate `server.events().on(id, eventName, handler)` call elsewhere in the file — no id string to keep in sync by hand between where a widget is declared and where its handler lives. Both styles work everywhere and can be mixed freely; see [`lumina/core/EventBinding.h`](include/lumina/core/EventBinding.h) for the (small) mechanism behind it.

## Two ways to build a tree

The snippet at the top uses the traditional style — construct each widget, call `.build()`, attach it via `.addChild()`. There's also a builder DSL where a bare `Widget(...)` statement, written inside a `Row`/`Column`/`Card`'s body, attaches itself as a child automatically:

```cpp
Row row(RowProps{.id = "controls", .gap = 12}, [] {
    Button("inc-btn", "Increment");
    Picker("mode-picker", {{"a", "Mode A"}, {"b", "Mode B"}}, "a");
});
```

Both produce identical trees and identical wire behavior — see [`examples/`](examples/) for the same app built both ways, side by side, and [`lumina/core/Builder.h`](include/lumina/core/Builder.h) for how the DSL's auto-attachment actually works (and its one real sharp edge, documented there).

## What's here

**48 widgets:** Alert, Autocomplete, Avatar, Badge, Breadcrumb, Button, Calendar, Chart, Checkbox, Chip, ColorPicker, Combobox, DatePicker, Dialog, Divider, Expansion, FileUpload, Gauge, GlowButton, Image, Knob, Label, Link, LiveChart, ListView, LogPanel, Menu, NotificationCenter, NumberInput, Picker, ProgressBar, RadioGroup, Rating, Slider, SortableList, Spinner, Splitter, Stepper, Switch, Table, Tabs, TagInput, TextArea, TextInput, Timeline, TimePicker, Tooltip, Tree

**4 layouts:** Row, Column, Card, Responsive (server-side device-class branching — the device class comes primarily from the client's own User-Agent plus touch-capability feature detection, the same mechanism Quasar's `Platform.is` uses (and, transitively, NiceGUI's frontend, which is built on Quasar), with viewport size demoted to a last-resort fallback rather than the primary signal — not a CSS media query either way, so it's genuine C++ branching, not styling)

**A full styling system**, all compiling straight to inline CSS: `Style` (background, border, corner radius, opacity, a Material-Design-style `elevation` preset scale (0-5) for box-shadow, typography, spacing, and the complete flexbox property set — `flexGrow`/`flexShrink`/`flexBasis`/`alignSelf`/`order` alongside the container-level `gap`/`alignItems`/`justifyContent`/`flexWrap`), `Color` (hex parsing, `lighten`/`darken`/`withAlpha`), `Length` (px/percent/auto), `Theme` (a named palette including semantic `success`/`warning`/`danger`/`info` colors), and `Attributes` (arbitrary HTML attributes — `aria-*`, `data-*`, anything — on any widget, patched independently just like style).

**Server introspection**, exposed the same way everything else is (plain accessors on `Server`, not a separate monitoring subsystem): `connections()`/`connectionCount()` (every open connection's own id, connected-since, remote address, User-Agent, device class, viewport, and live traffic counters) and `stats()` (uptime, connection-churn totals, and outbound/inbound message and byte totals across the server's whole lifetime, not just what's currently open) — see [`ConnectionInfo`](include/lumina/net/PerSocketData.hpp) and [`ServerStats`](include/lumina/net/ServerStats.hpp).

**Connection filtering**, checked during the WebSocket upgrade handshake itself, before it completes — a rejected client gets a plain HTTP 403, never a live connection: `ServerConfig::allowedRemoteAddresses` (a config/CLI-driven allowlist of exact IPs and/or IPv4 CIDR ranges, e.g. `["127.0.0.1", "10.0.0.0/24"]`, empty by default meaning unrestricted) for the common case with zero app code, plus `Server::onConnectionAttempt(handler)` as the escape hatch for anything that list can't express (GeoIP, a database lookup, time-of-day rules) — both checked independently when both are configured. See [`IpFilter.hpp`](include/lumina/net/IpFilter.hpp).

**Custom HTTP routes**, alongside (not instead of) the ordinary reactive WebSocket UI, all on the same `Server`/port: `onGet`/`onPost`/`onPut`/`onDelete`/`onPatch`/`onOptions`/`onHead`/`onAnyMethod`, plus `onCustomMethod(method, pattern, handler)` for a genuinely nonstandard verb (e.g. `"PURGE"`) uWS has no dedicated registration for. A handler gets uWS's own `HttpResponse`/`HttpRequest` directly — full read/write access to that one connection, including streaming a request body in and a response body out — and is free to build its response from the same widget/layout API the reactive UI uses (`Card`, `Column`, `Label`, ...). `Server::renderPage(res, content, title)` turns that widget tree into a complete, standalone HTML page — reusing the exact same default-widget CSS the reactive page itself ships, so a `Card` looks the same whether it's rendered live or as a one-shot response — without the app ever hand-writing an `<html>` tag. `Server::streamFileDownload(res, path)` streams a file back to the client in backpressure-aware chunks (not buffered fully in memory first) — the download-side counterpart to `onUpload(widgetId, directory, handler)`, which streams the request body straight to a file in `directory` as each chunk arrives (never accumulating the whole upload in memory, regardless of file size) and calls `handler(filename, sizeBytes)` once the file is fully written and closed. See [`http_routes_example.cpp`](examples/http_routes_example.cpp) for all of this working together on one server.

**Additional reactive pages**, not just one-shot responses: `Server::registerPage(pageId, path, build, method = "GET")` registers a genuine second (third, ...) page on the same `Server` — clicks, drags, typing, all of it wired up exactly the way `GET /`'s own UI already works, through the same `EventRouter`/WebSocket pipeline, not a separate mechanism. `Server::renderPageAll(pageId, build)`/`renderPageOn(pageId, build, states...)` are `renderAll`/`renderOn`'s own general form, scoped to just that page's connections — a re-render triggered by one page's own `State<T>` never reaches a tab looking at a different page, and vice versa. See [`http_routes_example.cpp`](examples/http_routes_example.cpp)'s own `/counter` page for a live example: open it in two tabs and click in one to watch the other update, while `GET /` and `GET /status` stay untouched.

## Documentation

Component-level reference, one page per area, each with runnable code:

- [`docs/CORE.md`](docs/CORE.md) — `State<T>`, `VNode`, diff/patch, `EventRouter`, the Builder DSL
- [`docs/LAYOUTS.md`](docs/LAYOUTS.md) — `Row`, `Column`, `Card`, `Responsive`
- [`docs/STYLE.md`](docs/STYLE.md) — `Style`, `Color`, `Length`, `Theme`, `Attributes`, `EdgeInsets`
- [`docs/WIDGETS.md`](docs/WIDGETS.md) — all 48 widgets, grouped by kind, with a usage snippet each
- [`docs/SERVER.md`](docs/SERVER.md) — `Server`, config, HTTP routes, uploads/downloads, extra pages, connection filtering, introspection

## Quick Start

The seven things you need to write your first Lumina app. See
[Building](#building) for how to compile and run it.

### 1. Start a server

```cpp
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/net/Server.hpp"

int main(int argc, char** argv) {
    auto config = lumina::config::ConfigLoader::load(argc, argv);
    lumina::net::Server<false> server(std::move(config));
    server.runWithSignalHandling();
}
```

Build and run it, then open `http://127.0.0.1:8080`. `Server<false>` is plain
HTTP; see [SSL](#7-build-with-ssl) below for `Server<true>`.

### 2. Build a UI

A UI is a tree of widgets, built by a function that returns a `VNode`. Two
ways to build the same tree — pick whichever reads better for the tree in
front of you, mix freely, both produce byte-identical output:

```cpp
using namespace lumina::widgets;
using namespace lumina::layouts;

// explicit: construct each widget, .build() it, attach via .addChild()
lumina::core::VNode buildUiExplicit() {
    Column root("app-root");
    root.addChild(Label("hello-label", "Hello, Lumina").build());
    return root.build();
}

// builder DSL: a bare Widget(...) statement inside a Row/Column/Card body
// attaches itself automatically -- no .addChild() calls
lumina::core::VNode buildUiDsl() {
    return Column(ColumnProps{.id = "app-root"}, [] {
        Label("hello-label", "Hello, Lumina");
    }).build();
}

lumina::net::Server<false> server(std::move(config), buildUiExplicit().getOutput());
```

`Row`/`Column`/`Card` hold other widgets. Every widget has a `.build()` that
returns a `VNode`. See [`docs/WIDGETS.md`](docs/WIDGETS.md) for the full
catalog, [`docs/LAYOUTS.md`](docs/LAYOUTS.md) for containers, and
[`docs/CORE.md`](docs/CORE.md#builder-dsl) for how the DSL's
auto-attachment actually works (plus its one sharp edge, documented there).

### 3. Style a widget

```cpp
Label hello("hello-label", "Hello, Lumina");
hello.style().textColor = lumina::style::Color::rgb(0x4c, 0x8d, 0xff);
hello.style().fontSize = 24;
```

Every widget has `.style()`, compiling straight to inline CSS — no
stylesheet. See [`docs/STYLE.md`](docs/STYLE.md).

### 4. Handle clicks

```cpp
lumina::core::State<int> count(0);

Button button("inc-btn", "Click me");
button.onClick([&count](const std::string&) {
    count.update([](int v) { return v + 1; });
});
```

Then tell the server to re-render whenever `count` changes:

```cpp
server.renderOn(buildUi, count);
```

Every interactive widget has `.on(eventName, handler)` plus a shortcut like
`.onClick()`/`.onChange()`. See [`docs/CORE.md`](docs/CORE.md).

### 5. Listen on custom paths

Alongside the reactive UI, register plain HTTP routes on the same server:

```cpp
server.onGet("/status", [](auto* res, auto* req) {
    res->end("OK");
});
```

`onGet`/`onPost`/`onPut`/`onDelete`/... cover the standard verbs. See
[`docs/SERVER.md`](docs/SERVER.md#custom-http-routes) for building full
pages, file uploads/downloads, and extra reactive pages.

### 6. Configure the server

Settings are merged in order — defaults, then `config/lumina.config.json`,
then CLI flags (CLI always wins):

```json
{ "host": "0.0.0.0", "port": 8080, "logLevel": "info" }
```

```bash
./project --port=9090 --log-level=debug
```

See [`docs/SERVER.md`](docs/SERVER.md#config) for every field and flag.

### 7. Build with SSL

TLS support is compiled in by default (`LUMINA_ENABLE_SSL`, on unless you
turn it off). Turn it on at runtime by pointing the config at a cert/key:

```json
"ssl": { "enabled": true, "certFile": "certs/dev-cert.pem", "keyFile": "certs/dev-key.pem" }
```

`certs/*.pem` is gitignored — never commit a private key, even a
self-signed localhost one. Generate your own local dev cert into the
existing `certs/` directory:

```bash
openssl req -x509 -newkey rsa:2048 -nodes -days 730 \
  -keyout certs/dev-key.pem -out certs/dev-cert.pem -subj "/CN=localhost"
```

```cpp
#ifdef LUMINA_SSL_ENABLED
if (useSsl) {
    lumina::net::Server<true> server(std::move(config));
    server.runWithSignalHandling();
}
#endif
```

SSL is opt-in at both build time and config time — a missing cert/key or a
non-TLS build falls back to plain HTTP instead of crashing. See `main.cpp`
for the full pattern.

## Testing

A [Catch2](https://github.com/catchorg/Catch2) suite covering the diff engine's keyed-matching and independent-patching guarantees, `State<T>`'s change-notification semantics, CSS generation for every `Style` field, and smoke tests across representative widgets — built as its own target, independent of `main.cpp` and the network layer entirely. See [Building from source](#method-2--build-from-source-this-repo) to run it.

## Project layout

```
├── include/lumina/       # public headers: core/ (VNode, Diff, State, EventRouter, Builder,
│                         #   EventBinding), style/ (Style, Color, Theme, ...), widgets/, layouts/, net/
├── src/                  # implementations mirroring include/
├── tests/                # Catch2 test suite, its own CMake target
├── examples/             # small standalone programs, each its own server -- see examples/README.md
├── docs/                 # component-level reference docs
├── www/index.html        # the entire client: WebSocket wiring, patch application,
│                         #   event delegation -- no build step, no framework
├── config/                # server config (host, port, TLS, ...)
└── main.cpp               # minimal entry point: load config, construct a Server, run it
```

## Design notes

A few deliberate choices worth calling out, since they're easy to assume were oversights rather than decisions:

- **One shared `Style` struct**, not separate container/item/leaf style types. A `Button`'s flex-item properties are simply unused; keeping one type avoids a combinatorial explosion of near-identical structs for marginal type safety.
- **No client-side virtual DOM.** The diff runs once, server-side, per render; the client is a dumb patch applier. Simpler, and the server already had to hold the authoritative tree anyway.
- **Real CSS flexbox, not a reimplementation.** `Row`/`Column`/`Card` emit literal `display:flex` — the browser's own layout engine does 100% of the actual positioning, so there's no Yoga-style approximation to keep in sync with the spec.
- **Escape hatches everywhere, not full CSS coverage.** `Style::rawCss` and `Attributes` cover anything the typed API doesn't model yet — deliberately, rather than chasing 1:1 CSS parity up front.
