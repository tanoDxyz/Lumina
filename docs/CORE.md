# Core

The reactive engine: state, tree, diff, event dispatch. Every widget and
layout is built on top of these five pieces.

## `State<T>`

[`lumina/core/State.h`](../include/lumina/core/State.h)

A reactive value. Holds a `T`, notifies subscribers when it changes.
Thread-safe — `get`/`set`/`update`/`subscribe` all lock internally.

```cpp
lumina::core::State<int> clickCount(0);

clickCount.subscribe([](int newValue) {
    // runs after every change, with the new value
});

clickCount.set(5);                          // replace
clickCount.update([](int v) { return v + 1; }); // read-then-write, race-free
```

`set()` skips the notify if the new value equals the old one (needs
`operator==`). `update()` reads and writes in one critical section, so two
threads calling it concurrently never both compute from the same stale
value and silently lose an increment.

## `VNode` and `escapeHtml`

[`lumina/core/VNode.h`](../include/lumina/core/VNode.h)

A single node in the server-side render tree: a stable `id` (also the
HTML element id, and what the diff engine addresses), its rendered
`output` HTML, and child nodes. Every widget's `.build()` returns one.

`escapeHtml(text)` escapes `& < > " '`. Every widget routes caller-supplied
text through it before interpolating into HTML — skipping this on
user-controlled text is an XSS opening.

## Diff and patch

[`lumina/core/Diff.h`](../include/lumina/core/Diff.h)

`diffTrees(previousTree, newTree)` compares two `VNode` trees by id (not
tree position) and returns a small list of patch ops — `SetOutputOp`
(replace a leaf's HTML), `AddChild`/`RemoveChild`, `SetStyleOp`,
`SetAttributesOp`, `SetValueOp` (patch a form control's value in place,
so focus/cursor position survive an unrelated re-render). One WebSocket
message carries the whole patch list; the client applies each op
directly, with no vdom of its own.

## `EventRouter`

[`lumina/core/EventRouter.h`](../include/lumina/core/EventRouter.h)

Maps a `(target id, event name)` pair to a handler, and dispatches
incoming client events. The client reports
`{"event": eventName, "target": id}` over the WebSocket; `Server`
parses it and calls `dispatch(target, event, value)`.

```cpp
server.events().on("inc-btn", "click", [&](const std::string&) {
    clickCount.update([](int v) { return v + 1; });
});
```

A handler that throws is caught and logged, not left to crash the
process — see `dispatch()`'s own doc comment.

## Builder DSL

[`lumina/core/Builder.h`](../include/lumina/core/Builder.h)

Lets a bare `Widget(...)` statement, written inside a
`Row`/`Column`/`Card` body, attach itself as a child automatically —
no `.addChild()` call:

```cpp
Row row(RowProps{.id = "controls", .gap = 12}, [] {
    Button("inc-btn", "Increment");
    Label("count-label", "0");
});
```

Works via `ChildRegistrar`: the container pushes itself onto a stack
while its body lambda runs, and each widget's destructor registers its
`build()` output with whatever's on top of that stack. Produces
byte-identical output to the explicit `.build()`/`.addChild()` style —
see [`examples/`](../examples/) for the same app built both ways.

**Sharp edge:** a *named* local variable registers when it goes out of
scope, not at its declaration line. Mixing a named local with bare
temporaries in the same body can silently reorder children — see the
file's own `@warning` for the safe pattern.

## `EventBinding`

[`lumina/core/EventBinding.h`](../include/lumina/core/EventBinding.h)

The plumbing behind a widget's `.on()`/`.onClick()` methods: routes to
whichever `EventRouter` the running `Server` set as current, so a
handler can be registered right where the widget is declared instead
of a separate `server.events().on(...)` call elsewhere in the file.
Both styles work everywhere and can be mixed freely.
