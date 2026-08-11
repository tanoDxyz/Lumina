# Server

[`lumina/net/Server.hpp`](../include/lumina/net/Server.hpp) is the
framework's runtime: it owns the uWS HTTP+WebSocket server, the
`EventRouter`, connection tracking, and every render call. One
`Server<SSL>` per process (`Server<false>` plain HTTP, `Server<true>` TLS).

## Minimal app

```cpp
auto config = lumina::config::ConfigLoader::load(argc, argv);

lumina::core::State<int> clickCount(0);
auto buildUi = [&] {
    Column root("app-root");
    Button inc("inc-btn", "Increment");
    inc.onClick([&](const std::string&) { clickCount.update([](int v){ return v + 1; }); });
    root.addChild(inc.build());
    root.addChild(Label("count-label", std::to_string(clickCount.get())).build());
    return root.build();
};

lumina::net::Server<false> server(std::move(config), buildUi().getOutput());
server.renderOn(buildUi, clickCount);   // re-render on state change or connect/disconnect
server.runWithSignalHandling();
```

`renderOn(build, states...)` is the one-line form of the pattern every
app needs: re-render when any of `states...` changes, and when a
connection opens or closes.
```cpp
// what renderOn() does under the hood
clickCount.subscribe([&](int) { server.renderAll(buildUi); });
server.onConnectionsChanged([&] { server.renderAll(buildUi); });
```

## Config

[`ConfigLoader.hpp`](../include/lumina/config/ConfigLoader.hpp) ·
[`ServerConfig.hpp`](../include/lumina/config/ServerConfig.hpp)

`ConfigLoader::load(argc, argv)` merges (in order) a JSON config file,
then CLI flags (`--port`, `--host`, `--log-level`, `--tick-ms`,
`--max-upload-bytes`, `--ssl-cert`/`--ssl-key`, ...) — CLI always wins.
Malformed values (out-of-range port, non-integer flag) throw
`std::invalid_argument` with a message naming the bad flag and value,
rather than silently truncating or wrapping.

## Custom HTTP routes

Alongside the reactive WebSocket UI, on the same `Server`/port:

```cpp
server.onGet("/status", [&server](auto* res, auto* req) {
    auto page = Column(ColumnProps{.id = "status-root"}, [] {
        Label("status-label", "OK");
    }).build();
    server.renderPage(res, page, "Status");
});
```

`onGet`/`onPost`/`onPut`/`onDelete`/`onPatch`/`onOptions`/`onHead` cover
the standard verbs; `onCustomMethod(method, pattern, handler)` handles a
nonstandard one (e.g. `PURGE`) uWS has no dedicated registration for. A
handler gets uWS's own `HttpResponse`/`HttpRequest` directly and can
build its response from the same widget API the reactive UI uses —
`Server::renderPage(res, tree, title)` wraps it into a full HTML page
using the same default CSS the live page ships.

## Uploads & downloads

```cpp
server.onUpload("avatar-upload", "./uploads", [](const std::string& filename, std::uintmax_t sizeBytes) {
    // called once the file is fully written and closed
});
```

`onUpload(widgetId, directory, handler)` streams the request body
straight to a file in `directory` as each chunk arrives — never
buffering the whole upload in memory, regardless of size.
`streamFileDownload(res, path)` is the download-side counterpart:
chunked, backpressure-aware (`tryEnd`/`onWritable`), not read fully into
memory first. See [`http_routes_example.cpp`](../examples/http_routes_example.cpp).

## Additional reactive pages

```cpp
server.registerPage("counter", "/counter", buildCounterPage);
server.renderPageOn("counter", buildCounterPage, counterState);
```

`registerPage(pageId, path, build, method = "GET")` adds a genuine
second page on the same server — clicks, typing, all wired through the
same `EventRouter`/WebSocket pipeline as `GET /`. `renderPageAll`/
`renderPageOn` are `renderAll`/`renderOn`'s scoped form: a re-render
triggered by one page's own state never reaches a tab looking at a
different page.

## Connection filtering

Checked during the WebSocket upgrade handshake, before it completes — a
rejected client gets a plain HTTP 403, never a live connection.

```cpp
server.onConnectionAttempt([](std::string_view remoteAddress, std::string_view userAgent) {
    return !remoteAddress.starts_with("10.0.0.");
});
```

`ServerConfig::allowedRemoteAddresses` (exact IPs and/or IPv4 CIDR
ranges, config/CLI-driven) covers the common case with zero app code;
`onConnectionAttempt` is the escape hatch for anything that list can't
express. Both are checked independently when both are configured.

## Introspection

```cpp
auto stats = server.stats();            // uptime, connection churn, traffic totals
auto conns = server.connections();       // per-connection id, device class, viewport, ...
```

See [`ConnectionInfo`](../include/lumina/net/PerSocketData.hpp) and
[`ServerStats`](../include/lumina/net/ServerStats.hpp), and
[`server_stats_example.cpp`](../examples/server_stats_example.cpp) for a
live dashboard built entirely from these two calls.
