#pragma once

#include "lumina/config/ServerConfig.hpp"
#include "lumina/core/Diff.h"
#include "lumina/core/EventBinding.h"
#include "lumina/core/EventRouter.h"
#include "lumina/net/IpFilter.hpp"
#include "lumina/net/detail/FileDownloadStream.hpp"
#include "lumina/net/detail/UploadFileWriter.hpp"
#include "lumina/net/PerSocketData.hpp"
#include "lumina/net/ServerStats.hpp"
#include "lumina/net/SessionRegistry.hpp"
#include "lumina/net/TickBroadcaster.hpp"
#include "lumina/util/Logger.hpp"
#include "lumina/util/Network.h"

#include <uwebsockets/App.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <charconv>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <string_view>

namespace lumina::net {

/// Owns one uWS App (plain HTTP/WS if `SSL` is false, TLS HTTPS/WSS if
/// true) plus its session registry and tick broadcaster. Serves the
/// default reactive page (`GET /`), any pages added via registerPage(),
/// and one shared `/ws` WebSocket route -- connections are told apart by
/// their own `?page=` query, see registerPage(). One instance per
/// process; not copyable or movable.
///
/// `SSL` is fixed at compile time by the caller (see
/// ServerConfig::resolveSsl), picking `App` vs `SSLApp` -- no runtime
/// branch on TLS anywhere in this file.
///
/// @par Threading model
/// Everything runs on the single uWS event-loop thread that calls run(),
/// except TickBroadcaster's own background thread. requestStop() and the
/// tick callback (both reachable from other threads) cross back over via
/// `loop->defer(...)` rather than touching a socket directly, since uWS
/// sockets aren't thread-safe.
template <bool SSL>
class Server {
public:
    /// The concrete uWS app type for this instantiation: `uWS::SSLApp` when
    /// `SSL` is true, `uWS::App` otherwise.
    using App = std::conditional_t<SSL, uWS::SSLApp, uWS::App>;
    /// The concrete WebSocket pointer type this server's handlers receive.
    using Socket = uWS::WebSocket<SSL, true, PerSocketData>;

    /// Constructs the app (with TLS options if `SSL`), reads the static
    /// page, sets the logger level, and registers routes. Doesn't bind a
    /// port or accept connections -- call run() for that.
    ///
    /// @param config  Fully-resolved, validated settings (see
    ///        ConfigLoader::load + ServerConfig::resolveSsl). Stored by
    ///        value.
    /// @param appHtml  Pre-rendered HTML spliced into `<!--LUMINA_APP-->`
    ///        in www/index.html -- typically a widget tree's
    ///        `.build().getOutput()`. Left empty, the placeholder is just
    ///        removed.
    /// @throws std::runtime_error if `config.staticRoot`/index.html can't
    ///         be opened. An unreadable SSL cert/key fails inside uWS
    ///         itself -- callers should confirm via
    ///         ServerConfig::resolveSsl first.
    // The parameter is named `serverConfig`, not `config`: naming it
    // `config` would shadow the member for the rest of this constructor,
    // so every later `config.foo` would silently read the moved-from
    // parameter instead of `this->config`. (This exact bug shipped once:
    // SSL construction read an empty cert/key path and failed inside
    // OpenSSL, surfacing as a misleading "port already in use" error.)
    explicit Server(lumina::config::ServerConfig serverConfig, std::string appHtml = {})
        : config(std::move(serverConfig)),
          indexHtml(loadIndexHtml(config.staticRoot, appHtml)),
          defaultWidgetCss(extractStyleBlock(indexHtml)) {
        util::Logger::instance().setLevel(util::logLevelFromString(config.logLevel));

        // Makes every widget's own optional .on() reach this Server's
        // EventRouter without needing a reference to the Server at all --
        // see lumina::core::setCurrentEventRouter()'s doc comment.
        lumina::core::setCurrentEventRouter(eventRouter);

        if constexpr (SSL) {
            app.emplace(uWS::SocketContextOptions{
                .key_file_name = config.ssl.keyFile.c_str(),
                .cert_file_name = config.ssl.certFile.c_str(),
                .passphrase = config.ssl.passphrase.c_str(),
            });
        } else {
            app.emplace();
        }

        configureRoutes();
    }

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    /// Binds the configured host/port and runs the uWS event loop,
    /// blocking until requestStop() drains it (see shutdownOnLoop()).
    /// Must be called from the thread that constructed this Server.
    ///
    /// @throws std::runtime_error if the bind fails (e.g. port already in
    ///         use) -- detected after `app->run()` returns by checking
    ///         whether onListen() ever saw a non-null listen token, since
    ///         uWS itself doesn't throw on a failed bind.
    void run() {
        app->listen(config.host, static_cast<int>(config.port),
                     [this](us_listen_socket_t* token) { onListen(token); });
        app->run();

        if (!listening) {
            throw std::runtime_error(std::format(
                "failed to bind {}:{} ({}) -- is the port already in use?",
                config.host, config.port, SSL ? "https/wss" : "http/ws"));
        }
    }

    /// Requests a graceful shutdown: thread-safe and idempotent, safe to
    /// call from a signal-watcher thread while run() blocks elsewhere.
    /// Returns immediately; shutdown finishes once run() returns. See
    /// runWithSignalHandling() for ready-made SIGINT/SIGTERM wiring.
    void requestStop() {
        uWS::Loop* currentLoop = loop.load();
        if (!currentLoop || stopRequested.exchange(true)) return;
        currentLoop->defer([this] { shutdownOnLoop(); });
    }

    /// Marshals `fn` onto the event-loop thread and returns immediately.
    /// Lets a background thread (a timer, a live data feed) safely mutate
    /// a State<T> and re-render: `server.defer([&]{ state.set(...);
    /// server.renderAll(build); })` runs both on the event-loop thread,
    /// same as any other State<T> subscriber.
    ///
    /// Thread-safe, non-blocking, cheap (just a queue push). A no-op if
    /// called before the server starts listening -- no loop to defer onto
    /// yet.
    ///
    /// @warning `fn` still runs ON the event-loop thread, so keep it cheap
    /// -- deferring the call is free, but the work inside it isn't; slow
    /// work here blocks every connection just like a slow event handler
    /// would.
    void defer(std::function<void()> fn) {
        uWS::Loop* currentLoop = loop.load();
        if (!currentLoop) return;
        currentLoop->defer(std::move(fn));
    }

    /// Registers `fn` to run every `interval`, always on the event-loop
    /// thread -- a TickBroadcaster plus the defer() hop, wired for you so
    /// a call site can't forget it.
    ///
    /// Safe to call any time after construction, including before run():
    /// ticks that fire before this Server is listening find no `loop` yet
    /// and are dropped, same as defer().
    ///
    /// Each call owns its own background thread. Simple over cheap --
    /// a handful of idle threads costs nothing worth a shared scheduler.
    /// Every ticker is stopped as part of this Server's own shutdown.
    void runEvery(std::chrono::milliseconds interval, std::function<void()> fn) {
        auto appTicker = std::make_unique<TickBroadcaster>(
            interval, [this, fn](std::uint64_t) { defer(fn); });
        appTicker->start();
        scheduledTickers.push_back(std::move(appTicker));
    }

    /// Convenience over run(): installs SIGINT/SIGTERM handlers for the
    /// duration of the call, so Ctrl-C (or `kill`) triggers the same
    /// graceful drain requestStop() does, then calls run().
    ///
    /// Pure boilerplate-elimination, not required: `std::signal` is
    /// process-wide, so an app embedding Server inside a larger process
    /// with its own signal handling should call run() directly and wire
    /// requestStop() itself instead. This is for the common case where a
    /// signal handler's only job is "stop this Server" -- every example
    /// in examples/ uses it.
    ///
    /// Mechanism: a function-local `static std::atomic<bool>` (the only
    /// state a signal handler may touch), a signal handler that just sets
    /// it, and a watcher thread that polls it and calls requestStop().
    /// requestStop() itself isn't called from the signal handler directly
    /// -- it isn't async-signal-safe (loop->defer allocates and locks) --
    /// so the watcher thread does that instead.
    ///
    /// `static`, not a member, because a signal handler is a plain
    /// `void(*)(int)` and can't capture `this`. Fine here: Server is one
    /// instance per process, so there's no ambiguity about which one.
    void runWithSignalHandling() {
        static std::atomic<bool> stopSignalReceived{false};
        stopSignalReceived.store(false, std::memory_order_relaxed);

        // A non-capturing lambda decays to a function pointer and can
        // still reference `stopSignalReceived` because it has static
        // storage duration -- same rule that lets a free function
        // reference a file-scope global.
        using SignalHandler = void (*)(int);
        const SignalHandler handler = [](int) {
            stopSignalReceived.store(true, std::memory_order_relaxed);
        };
        std::signal(SIGINT, handler);
        std::signal(SIGTERM, handler);

        std::thread watcher([this] {
            while (!stopSignalReceived.load(std::memory_order_relaxed)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            requestStop();
        });

        try {
            run();
        } catch (...) {
            stopSignalReceived.store(true, std::memory_order_relaxed);
            watcher.join();
            throw;
        }

        stopSignalReceived.store(true, std::memory_order_relaxed);
        watcher.join();
    }

    /// The event router client-reported events dispatch through -- see
    /// onMessage(). Register handlers via `server.events().on(targetId,
    /// eventName, handler)`, typically right after construction.
    lumina::core::EventRouter& events() { return eventRouter; }

    /// Called once a streamed upload for `widgetId` finishes -- every
    /// chunk is already written to disk by then (see onUpload()).
    /// `filename` is the sanitized on-disk name; `sizeBytes` its final
    /// size. Runs on the event-loop thread.
    using UploadCompleteHandler = std::function<void(const std::string& filename, std::uintmax_t sizeBytes)>;

    /// Streams every upload for `widgetId` straight to `directory` as
    /// bytes arrive, never buffering the body in memory (see `POST
    /// /upload/:id` in handleUpload()). `handler` runs once the file is
    /// fully written, with its final name and size.
    ///
    /// The client-reported filename (`X-Lumina-Filename`) is untrusted:
    /// only its final path component is kept, and an empty/`.`/`..`
    /// result falls back to `"upload"`. Sanitized here, inside the
    /// framework, since it's the framework that builds the destination
    /// path from it.
    ///
    /// `directory` is created if missing. Registering the same
    /// `widgetId` again replaces the previous registration. Uploads to
    /// an unregistered id get a plain 404.
    void onUpload(std::string widgetId, std::filesystem::path directory, UploadCompleteHandler handler) {
        uploadDestinations[std::move(widgetId)] =
            UploadDestination{std::move(directory), std::move(handler)};
    }

    /// A raw HTTP request handler -- the shape handleUpload() uses
    /// internally, shared by every onGet()/onPost()/.../onCustomMethod()
    /// below. Exposes uWS's own `HttpResponse`/`HttpRequest` directly
    /// rather than a Lumina-specific wrapper: a custom route is a
    /// one-shot request/response exchange, not part of the reactive
    /// pipeline, and uWS's own types already give a handler everything it
    /// needs -- headers, params, streaming request reads via
    /// `res->onData()`, streaming response writes via `tryEnd()`/
    /// `onWritable()` (see streamFileDownload()).
    ///
    /// A handler can build its response from Lumina's own widget/layout
    /// API -- build a tree, `.build().getOutput()`, `res->end(html)` --
    /// proving those primitives work outside the reactive pipeline too.
    /// See http_routes_example.cpp for a worked example.
    using HttpHandler = std::function<void(uWS::HttpResponse<SSL>*, uWS::HttpRequest*)>;

    /// Registers `handler` for `GET pattern` (uWS pattern syntax: `:name`
    /// params, `*` wildcards). Registering the same pattern again
    /// replaces the previous handler.
    void onGet(std::string pattern, HttpHandler handler) {
        app->get(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `POST`.
    void onPost(std::string pattern, HttpHandler handler) {
        app->post(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `PUT`.
    void onPut(std::string pattern, HttpHandler handler) {
        app->put(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `DELETE`.
    void onDelete(std::string pattern, HttpHandler handler) {
        app->del(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `PATCH`.
    void onPatch(std::string pattern, HttpHandler handler) {
        app->patch(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `OPTIONS`.
    void onOptions(std::string pattern, HttpHandler handler) {
        app->options(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Same as onGet(), for `HEAD`.
    void onHead(std::string pattern, HttpHandler handler) {
        app->head(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }
    /// Registers `handler` for `pattern` regardless of HTTP method --
    /// uWS's own `any()`. Runs for a request whose method doesn't match
    /// any other handler registered on the same pattern; a request whose
    /// method *does* match a more specific onGet()/onPost()/etc. on this
    /// same pattern goes to that one instead, never both.
    void onAnyMethod(std::string pattern, HttpHandler handler) {
        app->any(std::move(pattern), wrapHttpHandler(std::move(handler)));
    }

    /// Registers `handler` for requests to `pattern` whose HTTP method is
    /// exactly `method` (matched case-insensitively) -- for a genuinely
    /// nonstandard verb (`"REPORT"`, `"PURGE"`, an app-invented one, ...)
    /// none of onGet()/onPost()/.../onOptions() cover. uWS has no public
    /// "register an arbitrary method" API, so this builds on
    /// onAnyMethod() (matches every method) and simply skips calling
    /// `handler` when the request's own method doesn't match -- a plain
    /// 404 either way.
    ///
    /// @warning Only one handler per *pattern*, regardless of method --
    /// they all compete for the same uWS routing slot. Use different
    /// patterns for different custom methods on the same resource.
    void onCustomMethod(std::string method, std::string pattern, HttpHandler handler) {
        std::string lowerMethod(std::move(method));
        std::ranges::transform(
            lowerMethod, lowerMethod.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        app->any(
            std::move(pattern),
            [lowerMethod = std::move(lowerMethod), handler = std::move(handler)](
                uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) mutable {
                if (req->getMethod() != lowerMethod) {
                    res->writeStatus("404 Not Found")->end("no handler registered for this method on this path");
                    return;
                }
                handler(res, req);
            });
    }

    /// Streams the file at `path` to `res` as the response body,
    /// respecting TCP backpressure instead of buffering the whole file in
    /// memory -- the download-side counterpart to onUpload().
    ///
    /// Reads fixed-size chunks synchronously between backpressure-aware
    /// writes, via the same tryEnd()/onWritable()/onAborted() pattern
    /// uWS's own file-serving examples use, without their async-read
    /// machinery. `tryEnd()` stops the send loop as soon as the OS socket
    /// buffer fills, handing control back to `onWritable()` -- what makes
    /// this safe for a large file over a real network, not just
    /// localhost.
    ///
    /// @param res   Must not already have had `end()`/`tryEnd()` called.
    /// @param path  A missing or unreadable file gets a plain 404, not a
    ///        crash.
    void streamFileDownload(uWS::HttpResponse<SSL>* res, const std::filesystem::path& path) {
        std::error_code sizeError;
        const auto totalSize = std::filesystem::file_size(path, sizeError);
        if (sizeError) {
            res->writeStatus("404 Not Found")->end("file not found");
            return;
        }

        auto stream = std::make_shared<detail::FileDownloadStream<SSL>>(path, totalSize);
        if (!stream->file.is_open()) {
            res->writeStatus("404 Not Found")->end("file not found");
            return;
        }

        res->onAborted([stream] {
            // Nothing to do beyond letting `stream` (captured by this
            // lambda, kept alive by the shared_ptr) go out of scope once
            // the response object itself is torn down -- its own
            // ~ifstream closes the file. No further writes are attempted;
            // sendNextChunk() is never called again after this fires.
        });
        if (!stream->sendNextChunk(res)) {
            res->onWritable([stream, res](std::uintmax_t) { return stream->sendNextChunk(res); });
        }
    }

    /// Renders `content` as a complete, standalone HTML page and sends it
    /// as the response, so a custom HTTP route never has to hand-write
    /// `<!doctype>`/`<html>`/`<head>` boilerplate itself.
    ///
    /// Reuses `defaultWidgetCss` (extracted from `staticRoot/index.html`
    /// at construction) so a `Card`/`Label` with no `.style()` calls
    /// looks the same here as on the reactive page. Deliberately excludes
    /// the WebSocket bootstrap script `GET /` ships with -- this is a
    /// one-shot response, not a live connection.
    ///
    /// @param res     Must not already have had `end()`/`tryEnd()` called.
    /// @param content The built widget tree for this page's body.
    /// @param title   Page `<title>`, HTML-escaped automatically.
    void renderPage(
        uWS::HttpResponse<SSL>* res, const lumina::core::VNode& content, std::string_view title = "Lumina") {
        std::string html;
        html.reserve(defaultWidgetCss.size() + content.getOutput().size() + 256);
        html += "<!doctype html><html><head><meta charset=\"utf-8\"><title>";
        html += lumina::core::escapeHtml(title);
        html += "</title><style>";
        html += defaultWidgetCss;
        html += "</style></head><body>";
        html += content.getOutput();
        html += "</body></html>";
        res->writeHeader("Content-Type", "text/html; charset=utf-8");
        res->end(html);
    }

    /// @return A snapshot of every open connection. Cheap enough to call
    ///         on every re-render -- pointer-chases and copies, no
    ///         network round trip.
    std::vector<lumina::net::ConnectionInfo> connections() const { return registry.snapshot(); }

    /// @return The number of open connections, without paying for a full
    ///         snapshot when only the count is needed.
    std::size_t connectionCount() const { return registry.size(); }

    /// @return A fresh snapshot of this Server's own operational health --
    ///         uptime, connection churn, traffic totals. See
    ///         server_stats_example.cpp.
    lumina::net::ServerStats stats() const {
        return lumina::net::ServerStats{
            .startedAt = startedAt,
            .currentConnections = registry.size(),
            .totalConnectionsAccepted = totalConnectionsAccepted,
            .totalConnectionsClosed = totalConnectionsClosed,
            .totalMessagesSent = registry.totalMessagesSent(),
            .totalBytesSent = registry.totalBytesSent(),
            .totalMessagesReceived = totalMessagesReceived,
            .totalBytesReceived = totalBytesReceived,
        };
    }

    /// Registers `path` as a second, genuinely reactive page -- a real
    /// sibling of `GET /`, not a one-shot renderPage() response. Widget
    /// interactions on it (clicks, drags, typing) work exactly like the
    /// main page, since a connection to it goes through the same
    /// EventRouter/PerSocketData/onMessage pipeline (see
    /// PerSocketData::pageId); registerPage() just adds the routing so
    /// the right connections get the right page's re-renders (see
    /// renderPageAll()).
    ///
    /// `build` runs once here for the initial HTML. Pass the *same*
    /// `build` to renderPageOn()/renderPageAll() to wire this page's live
    /// updates -- registerPage() only handles the initial load.
    ///
    /// @param pageId  URL-safe id (`[A-Za-z0-9_-]+`, not already
    ///        registered) -- travels as `/ws?page=<pageId>` so the server
    ///        can tell this page's connections apart from others. Pass
    ///        the same string to renderPageOn()/renderPageAll().
    /// @param path    HTTP path this page is served at, e.g. `"/status"`.
    /// @param build   Builds this page's tree -- same shape renderAll()/
    ///        renderOn() take.
    /// @param method  HTTP method this page is served under (`GET` by
    ///        default; any other verb onCustomMethod() accepts also
    ///        works, e.g. `"POST"` for a `<form>` submission target).
    /// @throws std::invalid_argument if `pageId` is empty, invalid, or
    ///         already registered.
    /// @throws std::runtime_error under the same conditions
    ///         loadIndexHtml() documents (missing index.html, or one
    ///         missing the `__LUMINA_WS_QUERY__` placeholder).
    void registerPage(
        std::string pageId, std::string path, std::function<lumina::core::VNode()> build,
        std::string method = "GET") {
        if (pageId.empty()) {
            throw std::invalid_argument("registerPage(): pageId must not be empty -- \"\" is reserved for GET /");
        }
        if (!std::ranges::all_of(pageId, [](unsigned char c) { return std::isalnum(c) || c == '-' || c == '_'; })) {
            throw std::invalid_argument("registerPage(): pageId \"" + pageId + "\" must match [A-Za-z0-9_-]+");
        }
        if (registeredPageIds.contains(pageId)) {
            throw std::invalid_argument("registerPage(): pageId \"" + pageId + "\" is already registered");
        }
        registeredPageIds.insert(pageId);

        std::string pageHtml = loadIndexHtml(config.staticRoot, build().getOutput(), pageId);
        auto serve = [this, pageHtml = std::move(pageHtml)](uWS::HttpResponse<SSL>* res, uWS::HttpRequest*) {
            res->writeHeader("Content-Type", "text/html; charset=utf-8");
            res->end(pageHtml);
        };

        std::string upperMethod = method;
        std::ranges::transform(
            upperMethod, upperMethod.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (upperMethod == "GET") {
            app->get(std::move(path), std::move(serve));
        } else {
            onCustomMethod(std::move(method), std::move(path), std::move(serve));
        }
    }

    /// Registers `handler` to run, on the event-loop thread, whenever a
    /// connection opens or closes. Every registered handler is kept and
    /// called, in order -- unlike onConnectionAttempt() (a real
    /// either/or gate), there's no conflict running several "something
    /// changed, re-render" reactions side by side. This is what lets
    /// renderOn() (the default page) and renderPageOn() (each registered
    /// page) coexist without one clobbering the other.
    void onConnectionsChanged(std::function<void()> handler) {
        connectionsChangedHandlers.push_back(std::move(handler));
    }

    /// Registers `handler` to run whenever any connection reports a new
    /// viewport size. Same no-argument shape as onConnectionsChanged() --
    /// a handler that cares about a specific connection's size reads it
    /// back out of connections().
    void onViewportChanged(std::function<void()> handler) {
        viewportChangedHandler = std::move(handler);
    }

    /// Registers `handler` as a second gate on which connections may open,
    /// checked during the upgrade handshake alongside (and in addition
    /// to) `ServerConfig::allowedRemoteAddresses` -- a connection must
    /// pass both when both are configured. The escape hatch for anything
    /// `allowedRemoteAddresses` can't express (IPv6, GeoIP, a database
    /// lookup, time-of-day rules).
    ///
    /// `handler` gets the connecting client's remote address and
    /// User-Agent, returns `true` to allow, `false` to reject with a
    /// plain 403. Only one handler is kept; registering again replaces
    /// it. Unregistered (default), this gate never rejects anything.
    ///
    /// @warning Runs on the event-loop thread, before this connection has
    /// an id or is tracked -- keep it fast and synchronous, not blocking
    /// I/O.
    void onConnectionAttempt(std::function<bool(std::string_view remoteAddress, std::string_view userAgent)> handler) {
        connectionAttemptHandler = std::move(handler);
    }

    /// Broadcasts a `{"op":"setText","target":target,"value":value}` patch
    /// to every connected client -- the minimal patch schema
    /// broadcastTick() also uses. Anything that wants to push one changed
    /// node (typically a State<T> subscriber) calls this directly, rather
    /// than re-rendering and diffing a whole tree.
    ///
    /// @warning Event-loop thread only, like everything touching
    /// `registry`. A subscriber driven by a timer or another thread needs
    /// to hop over via `defer()` first.
    void broadcastText(std::string_view target, std::string_view value) {
        const nlohmann::json patch{{"op", "setText"}, {"target", target}, {"value", value}};
        registry.broadcast(patch.dump());
    }

    /// Serializes `patches` (typically lumina::core::diffTrees's output)
    /// as one JSON array and broadcasts it in a single message -- one
    /// round trip per re-render, not one per op. A no-op when `patches`
    /// is empty.
    /// @warning Same event-loop-thread-only rule as broadcastText().
    void broadcastPatches(const std::vector<lumina::core::PatchOp>& patches) {
        if (patches.empty()) return;
        nlohmann::json batch = nlohmann::json::array();
        for (const auto& patch : patches) {
            batch.push_back(lumina::core::toJson(patch));
        }
        registry.broadcast(batch.dump());
    }

    /// Same as broadcastPatches(), but to exactly one connection -- for
    /// content that genuinely differs per connection (see
    /// responsive_example.cpp), where broadcasting the same patches to
    /// everyone would be wrong, not just wasteful.
    /// @warning Same event-loop-thread-only rule as broadcastPatches().
    void sendPatchesTo(std::uint64_t connectionId, const std::vector<lumina::core::PatchOp>& patches) {
        if (patches.empty()) return;
        nlohmann::json batch = nlohmann::json::array();
        for (const auto& patch : patches) {
            batch.push_back(lumina::core::toJson(patch));
        }
        registry.sendTo(connectionId, batch.dump());
    }

    /// Rebuilds the UI tree via `build` and sends each connection
    /// whatever patches turn its last-received tree into the new one --
    /// for the common case where every connection sees the same tree
    /// (see responsive_example.cpp for a per-connection alternative).
    ///
    ///   auto buildUi = [&] { return /* ...build a tree... */; };
    ///   clickCount.subscribe([&](int) { server.renderAll(buildUi); });
    ///   server.onConnectionsChanged([&] { server.renderAll(buildUi); });
    ///
    /// See renderOn() for a convenience that wires this pair for you.
    ///
    /// `build` runs once per call, not once per connection -- the result
    /// is diffed independently against each connection's own baseline, so
    /// a connection that joined since the last render still gets a
    /// correct "replace everything" patch.
    ///
    /// Just renderPageAll("", build) -- see that function for what `""`
    /// means.
    /// @warning Event-loop thread only, same as broadcastPatches().
    void renderAll(const std::function<lumina::core::VNode()>& build) { renderPageAll("", build); }

    /// renderAll()'s general form: rebuilds `pageId`'s tree via `build`
    /// and sends patches only to connections currently on *that* page.
    /// `pageId == ""` is the default `GET /` page; any other value
    /// targets a registerPage()'d page's own connections (see
    /// PerSocketData::pageId).
    ///
    /// This is what keeps two reactive pages from corrupting each
    /// other's diff baselines: without the `pageId` filter, a re-render
    /// for one page's tree could land on a connection viewing a
    /// different page. `build` is skipped entirely when no connection is
    /// currently on `pageId`.
    ///
    /// Stale diff-baseline pruning runs against *every* open connection,
    /// not just this page's -- pruning against the filtered subset would
    /// wrongly discard other pages' still-valid baselines.
    /// @warning Event-loop thread only, same as broadcastPatches().
    void renderPageAll(const std::string& pageId, const std::function<lumina::core::VNode()>& build) {
        const auto allConnections = connections();

        std::vector<ConnectionInfo> pageConnections;
        std::ranges::copy_if(
            allConnections, std::back_inserter(pageConnections),
            [&pageId](const auto& c) { return c.pageId == pageId; });

        if (!pageConnections.empty()) {
            const lumina::core::VNode newTree = build();
            for (const auto& connection : pageConnections) {
                auto& previous = previousTreeByConnection[connection.id];
                const auto patches = lumina::core::diffTrees(previous, newTree);
                sendPatchesTo(connection.id, patches);
                previous = newTree;
            }
        }

        // Drop diff baselines for connections that have since closed --
        // otherwise this map grows for the lifetime of the process, one
        // stale VNode per connection that will never reconnect. Same
        // pruning main.cpp's own hand-written renderAll() already does.
        std::erase_if(previousTreeByConnection, [&allConnections](const auto& entry) {
            return std::ranges::none_of(
                allConnections, [&entry](const auto& c) { return c.id == entry.first; });
        });
    }

    /// Wires up the two calls a renderAll()-based app almost always
    /// needs together -- purely additive, not a replacement. Equivalent
    /// to:
    ///
    ///   onConnectionsChanged([&] { renderAll(build); });
    ///   states1.subscribe([&](const auto&) { renderAll(build); });
    ///   states2.subscribe([&](const auto&) { renderAll(build); });
    ///
    /// Reach for the spelled-out form instead when you need only some
    /// states to trigger a render, or different states to drive
    /// different rebuilds.
    /// @warning Event-loop thread only, same as renderAll(). Only
    /// registers -- doesn't render immediately, since the initial page
    /// already came from the static HTML this Server was constructed
    /// with.
    template <typename... States>
    void renderOn(std::function<lumina::core::VNode()> build, States&... states) {
        renderPageOn("", std::move(build), states...);
    }

    /// renderOn()'s general form -- see renderPageAll() for `pageId`.
    /// Use this instead of renderOn() for any registerPage()'d page,
    /// passing the same `pageId`; plain renderOn() would target the
    /// default page's connections instead.
    template <typename... States>
    void renderPageOn(std::string pageId, std::function<lumina::core::VNode()> build, States&... states) {
        onConnectionsChanged([this, pageId, build] { renderPageAll(pageId, build); });
        (states.subscribe([this, pageId, build](const auto&) { renderPageAll(pageId, build); }), ...);
    }

private:
    /// Reads `staticRoot/index.html`, splices `appHtml` into
    /// `<!--LUMINA_APP-->` (if non-empty), and points the WebSocket
    /// bootstrap at `/ws`, optionally tagged `?page=<pageId>`. Called
    /// once per page -- from the constructor for `GET /`, and once from
    /// registerPage() per additional page -- so every response is served
    /// from an already-built string, no per-request disk I/O.
    ///
    /// @param pageId  "" for the default page (bare `/ws`); any other
    ///        value tags the connection with `?page=<pageId>` (see
    ///        PerSocketData::pageId). Must match `[A-Za-z0-9_-]+` --
    ///        enforced by registerPage(), not here.
    /// @throws std::runtime_error if the file can't be opened, or
    ///         `pageId` is non-empty but the file has no
    ///         `__LUMINA_WS_QUERY__` placeholder -- failing loudly here
    ///         beats every visitor silently seeing the wrong page's
    ///         connections merged with the default page's.
    static std::string loadIndexHtml(
        const std::string& staticRoot, const std::string& appHtml, const std::string& pageId = {}) {
        const std::filesystem::path path = std::filesystem::path(staticRoot) / "index.html";
        std::ifstream stream(path);
        if (!stream.is_open()) {
            throw std::runtime_error("could not open " + path.string() +
                                      " -- check staticRoot in your config");
        }
        std::ostringstream buffer;
        buffer << stream.rdbuf();
        std::string html = buffer.str();

        if (!appHtml.empty()) {
            constexpr std::string_view placeholder = "<!--LUMINA_APP-->";
            if (const auto pos = html.find(placeholder); pos != std::string::npos) {
                html.replace(pos, placeholder.size(), appHtml);
            }
            // A missing placeholder is not an error -- appHtml is simply
            // unused, which is preferable to crashing a working server over
            // a static page that no longer has a spot for it.
        }

        constexpr std::string_view wsQueryPlaceholder = "__LUMINA_WS_QUERY__";
        if (const auto pos = html.find(wsQueryPlaceholder); pos != std::string::npos) {
            const std::string wsQuery = pageId.empty() ? std::string{} : ("?page=" + pageId);
            html.replace(pos, wsQueryPlaceholder.size(), wsQuery);
        } else if (!pageId.empty()) {
            throw std::runtime_error(
                "registerPage(\"" + pageId +
                "\", ...) needs staticRoot/index.html to contain the __LUMINA_WS_QUERY__ placeholder in its "
                "WebSocket connection URL -- without it, this page's connections can't be told apart from "
                "GET /'s own. See www/index.html's own copy for where it belongs.");
        }
        // A missing placeholder with an empty pageId is not an error, same
        // reasoning as <!--LUMINA_APP--> above -- the default page simply
        // connects to bare /ws, exactly as it did before this placeholder
        // existed.

        return html;
    }

    /// Pulls the contents of `html`'s first `<style>...</style>` block --
    /// the default-widget CSS `index.html` ships -- so renderPage() can
    /// reuse it for a one-shot page. Called once from the constructor.
    /// No `<style>` block found isn't an error; renderPage() just renders
    /// without default styling.
    static std::string extractStyleBlock(const std::string& html) {
        constexpr std::string_view openTag = "<style>";
        constexpr std::string_view closeTag = "</style>";
        const auto start = html.find(openTag);
        if (start == std::string::npos) return {};
        const auto contentStart = start + openTag.size();
        const auto end = html.find(closeTag, contentStart);
        if (end == std::string::npos) return {};
        return html.substr(contentStart, end - contentStart);
    }

    /// Registers `GET /` (serves cached `indexHtml`), `POST /upload/:id`
    /// (see handleUpload()), and the `/ws` upgrade. Called once from the
    /// constructor.
    void configureRoutes() {
        app->get("/", [this](auto* res, auto* /*req*/) {
            res->writeHeader("Content-Type", "text/html; charset=utf-8");
            res->end(indexHtml);
        });

        app->post("/upload/:id", [this](auto* res, auto* req) { handleUpload(res, req); });

        typename App::template WebSocketBehavior<PerSocketData> behavior;
        behavior.maxPayloadLength = 16 * 1024;
        // req (and its headers) is only reachable here -- by the time
        // `open` fires, it's gone -- so User-Agent is copied forward now.
        // This is also the only point a connection can be rejected with a
        // real 403 instead of completing the handshake first. The
        // handshake negotiation itself is copied verbatim from uWS's own
        // UpgradeSync.cpp example.
        behavior.upgrade = [this](
                                uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req,
                                struct us_socket_context_t* context) {
            const std::string remoteAddress(res->getRemoteAddressAsText());
            const std::string userAgent(req->getHeader("user-agent"));
            // Which reactive page this connection is for -- "" for the
            // default page, or the id registerPage() baked in. Same
            // "captured now or never" reasoning as userAgent above.
            const std::string pageId(req->getQuery("page"));

            if (!lumina::net::isAddressAllowed(remoteAddress, config.allowedRemoteAddresses)) {
                util::Logger::instance().info(
                    "rejected connection from {} (not in allowedRemoteAddresses)", remoteAddress);
                res->writeStatus("403 Forbidden")->end("connection not allowed");
                return;
            }
            if (connectionAttemptHandler &&
                !invokeGuarded(
                    "onConnectionAttempt()", [&] { return connectionAttemptHandler(remoteAddress, userAgent); })) {
                util::Logger::instance().info(
                    "rejected connection from {} (onConnectionAttempt() returned false)", remoteAddress);
                res->writeStatus("403 Forbidden")->end("connection not allowed");
                return;
            }

            PerSocketData initial;
            initial.remoteAddress = remoteAddress;
            initial.userAgent = userAgent;
            initial.pageId = pageId;
            res->template upgrade<PerSocketData>(
                std::move(initial), req->getHeader("sec-websocket-key"), req->getHeader("sec-websocket-protocol"),
                req->getHeader("sec-websocket-extensions"), context);
        };
        behavior.open = [this](Socket* ws) { onOpen(ws); };
        behavior.message = [this](Socket* ws, std::string_view message, uWS::OpCode) {
            onMessage(ws, message);
        };
        behavior.drain = [this](Socket* ws) { onDrain(ws); };
        behavior.close = [this](Socket* ws, int code, std::string_view reason) {
            onClose(ws, code, reason);
        };

        app->template ws<PerSocketData>("/ws", std::move(behavior));
    }

    /// Percent-decodes a `%XX`-escaped string (what `encodeURIComponent()`
    /// produces client-side for `X-Lumina-Filename` -- see handleUpload()
    /// -- since raw HTTP headers can't carry arbitrary bytes). A
    /// malformed escape (trailing `%`, or not followed by two hex digits)
    /// is left as a literal character rather than rejected.
    static std::string decodeUriComponent(std::string_view text) {
        std::string result;
        result.reserve(text.size());
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '%' && i + 2 < text.size() &&
                std::isxdigit(static_cast<unsigned char>(text[i + 1])) &&
                std::isxdigit(static_cast<unsigned char>(text[i + 2]))) {
                result += static_cast<char>(std::stoi(std::string(text.substr(i + 1, 2)), nullptr, 16));
                i += 2;
            } else {
                result += text[i];
            }
        }
        return result;
    }

    /// Invokes `fn` and logs (doesn't propagate) any exception it throws.
    /// Every app-supplied callback Server invokes directly from a uWS
    /// handler goes through this -- a uWS callback can't tolerate an
    /// escaping exception, so one buggy app callback must never crash the
    /// process for every connection. For a `bool`-returning `fn`
    /// (onConnectionAttempt), a throw yields `false` -- fail closed.
    /// @param context  Short description folded into the log line.
    template <typename Fn>
    static auto invokeGuarded(std::string_view context, Fn&& fn) {
        using Result = std::invoke_result_t<Fn>;
        try {
            return fn();
        } catch (const std::exception& error) {
            util::Logger::instance().error("{} threw: {}", context, error.what());
            if constexpr (!std::is_void_v<Result>) return Result{};
        } catch (...) {
            util::Logger::instance().error("{} threw a non-std::exception", context);
            if constexpr (!std::is_void_v<Result>) return Result{};
        }
    }

    /// Adapts a Lumina-facing `HttpHandler` into a callable uWS's own
    /// `app->get()`/`post()`/etc. accept -- a thin wrapper so
    /// onGet()/onPost()/.../onAnyMethod() all funnel through one
    /// conversion point instead of repeating it.
    static auto wrapHttpHandler(HttpHandler handler) {
        return [handler = std::move(handler)](uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) mutable {
            handler(res, req);
        };
    }

    /// `POST /upload/:id` -- accepts the *raw* request body as one
    /// file's bytes (not `multipart/form-data`: a `File` can go straight
    /// to `fetch`/`XMLHttpRequest` as the body, no encoding needed),
    /// streamed to disk via `onData(chunk, isLast)` -- each chunk is
    /// written then discarded, so at most one chunk is ever held in
    /// memory regardless of upload size. `onUpload()`'s
    /// `UploadCompleteHandler` runs once, after the file is closed.
    ///
    /// Two size checks: `Content-Length` (when sent) is checked up front
    /// so an oversized upload is rejected before any byte is read; the
    /// running written total is also checked as chunks arrive, as the
    /// backstop for chunked transfer-encoding (no `Content-Length` to
    /// check). Either way, going over the cap deletes what was already
    /// written rather than leaving a truncated file behind.
    void handleUpload(uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) {
        const std::string widgetId(req->getParameter("id"));
        const auto destinationIt = uploadDestinations.find(widgetId);
        if (destinationIt == uploadDestinations.end()) {
            res->writeStatus("404 Not Found")->end("no upload handler registered for this id");
            return;
        }

        if (const std::string_view contentLength = req->getHeader("content-length"); !contentLength.empty()) {
            std::uint64_t declaredSize = 0;
            std::from_chars(contentLength.data(), contentLength.data() + contentLength.size(), declaredSize);
            if (declaredSize > config.maxUploadBytes) {
                res->writeStatus("413 Payload Too Large")->end("upload exceeds maxUploadBytes");
                return;
            }
        }

        // Sanitized here, inside the framework -- only the final path
        // component is kept, empty/"."/".." falls back to "upload".
        std::string safeName = decodeUriComponent(req->getHeader("x-lumina-filename"));
        // Strips control characters, including a literal NUL -- native
        // filesystem APIs treat NUL as a string terminator, which would
        // otherwise silently truncate the on-disk filename.
        std::erase_if(safeName, [](unsigned char c) { return c < 0x20; });
        if (const auto slashPos = safeName.find_last_of("/\\"); slashPos != std::string::npos) {
            safeName = safeName.substr(slashPos + 1);
        }
        if (safeName.empty() || safeName == "." || safeName == "..") {
            safeName = "upload";
        }

        // Captured by value: `destinationIt` is only valid for this call,
        // but onData's callback fires later, asynchronously.
        const UploadDestination destination = destinationIt->second;
        const std::uint64_t maxBytes = config.maxUploadBytes;

        std::error_code dirError;
        std::filesystem::create_directories(destination.directory, dirError);
        auto writer = std::make_shared<detail::UploadFileWriter>(destination.directory / safeName);
        if (dirError || !writer->file.is_open()) {
            res->writeStatus("500 Internal Server Error")->end("could not open destination file for writing");
            return;
        }

        res->onData([res, writer, maxBytes, safeName, handler = destination.handler](
                        std::string_view chunk, bool isLast) {
            if (writer->failed) return;
            writer->file.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            writer->bytesWritten += chunk.size();
            if (writer->bytesWritten > maxBytes) {
                writer->discardPartialFile();
                res->writeStatus("413 Payload Too Large")->end("upload exceeds maxUploadBytes");
                return;
            }
            if (isLast) {
                writer->file.close();
                // The upload already succeeded at this point, so
                // res->end("ok") always runs even if the app's handler
                // throws.
                invokeGuarded("onUpload() completion handler", [&] { handler(safeName, writer->bytesWritten); });
                res->end("ok");
            }
        });
        res->onAborted([writer]() {
            // A client disconnecting mid-upload is normal, not an error --
            // but there's a real partial file on disk to clean up, so an
            // aborted upload never leaves a truncated file that looks
            // complete.
            writer->discardPartialFile();
        });
    }

    /// Logs the address(es) this server can be reached at, after a
    /// successful bind. `config.host` is echoed verbatim for a specific
    /// address, but "0.0.0.0" (all interfaces) isn't something anyone can
    /// type into a browser, so that case logs 127.0.0.1 plus every
    /// machine-local IPv4 address instead.
    void logListeningAddresses() const {
        const std::string_view scheme = SSL ? "https" : "http";

        if (config.host != "0.0.0.0") {
            util::Logger::instance().info(
                "listening on {}://{}:{}", scheme, config.host, config.port);
            return;
        }

        util::Logger::instance().info(
            "listening on {}://127.0.0.1:{} (local)", scheme, config.port);
        for (const auto& ip : util::localIPv4Addresses()) {
            util::Logger::instance().info(
                "  also reachable at {}://{}:{} (same network)", scheme, ip, config.port);
        }
    }

    /// uWS listen callback, fired once on the event-loop thread when the
    /// bind attempt completes (successfully or not). On success, captures
    /// the thread-local `uWS::Loop*` (needed later by requestStop() and the
    /// tick callback to safely cross back onto this thread) and starts the
    /// TickBroadcaster.
    /// @param token  Non-null listen-socket handle on success, `nullptr` on
    ///        a failed bind (checked by run() after `app_->run()` returns).
    void onListen(us_listen_socket_t* token) {
        listening = token != nullptr;
        if (!listening) return;

        loop.store(uWS::Loop::get());
        logListeningAddresses();

        ticker = std::make_unique<TickBroadcaster>(config.tickInterval, [this](std::uint64_t tick) {
            // Cross-thread hop: this lambda runs on TickBroadcaster's thread
            // and must never touch a socket. defer() marshals the real work
            // back onto the loop thread.
            loop.load()->defer([this, tick] { broadcastTick(tick); });
        });
        ticker->start();
    }

    /// WebSocketBehavior::open handler: assigns the connection its ID,
    /// connectedSince, and remoteAddress, and starts tracking it in
    /// `registry`. Runs on the event-loop thread.
    void onOpen(Socket* ws) {
        ws->getUserData()->id = nextConnectionId.fetch_add(1);
        ws->getUserData()->connectedSince = std::chrono::system_clock::now();
        // remoteAddress/userAgent/pageId are already set -- see
        // configureRoutes()'s own `upgrade` handler, which always runs
        // before `open`.
        registry.add(ws);
        totalConnectionsAccepted += 1;
        util::Logger::instance().info(
            "connection {} opened ({} active)", ws->getUserData()->id, registry.size());
        // Guarded per-handler: a throwing handler for one page must not
        // stop other pages' own re-renders from running.
        for (const auto& handler : connectionsChangedHandlers) {
            invokeGuarded("onConnectionsChanged() handler", handler);
        }
    }

    /// WebSocketBehavior::message handler. Parses `{"event": ..., "target":
    /// ...}` and routes it through `eventRouter`. The client is never
    /// trusted: malformed JSON, missing fields, and unregistered targets
    /// are all expected, safely-ignored outcomes, not crashes.
    void onMessage(Socket* ws, std::string_view message) {
        // Counted before parsing, so traffic stats reflect what arrived
        // regardless of whether it was understood.
        ws->getUserData()->messagesReceived += 1;
        ws->getUserData()->bytesReceived += message.size();
        ws->getUserData()->lastMessageAt = std::chrono::system_clock::now();
        totalMessagesReceived += 1;
        totalBytesReceived += message.size();

        // One try/catch covers parsing and field extraction: a
        // syntactically valid payload that isn't a JSON *object* (a bare
        // `42`, `[1,2,3]`, `null`, ...) parses fine but throws
        // `type_error` the moment `.value(...)` is called on it, same as
        // a field that exists with the wrong type. `nlohmann::json::
        // exception` is the common base for both parse_error and
        // type_error, so one catch covers every malformed shape.
        std::string eventName;
        std::string target;
        std::string value;
        try {
            const nlohmann::json payload = nlohmann::json::parse(message);
            // .value(key, default): a missing field falls through to the
            // empty-string check below instead of throwing.
            eventName = payload.value("event", std::string{});
            target = payload.value("target", std::string{});
            // `value` is always a JSON string or null client-side, never
            // a bare number/bool, so this check safely defaults to "" --
            // a plain Button click hands handlers an empty string.
            if (payload.contains("value") && payload["value"].is_string()) {
                value = payload["value"].get<std::string>();
            }
        } catch (const nlohmann::json::exception& error) {
            util::Logger::instance().debug(
                "connection {} sent an unusable payload ({} bytes, ignored): {}",
                ws->getUserData()->id, message.size(), error.what());
            return;
        }
        if (eventName.empty() || target.empty()) {
            util::Logger::instance().debug(
                "connection {} sent an event payload missing event/target (ignored)",
                ws->getUserData()->id);
            return;
        }

        // Special-cased ahead of EventRouter: this needs `ws` itself, to
        // record the size on that connection's own PerSocketData, which
        // EventRouter's (targetId, eventName, value) signature can't
        // carry. Every other event goes through EventRouter as usual.
        if (target == "__client__" && eventName == "viewport") {
            // "<deviceClass>,<width>,<height>". deviceClass ("mobile"/
            // "tablet"/"desktop", classified client-side) is the primary
            // signal classifyDevice() uses; width/height are a fallback
            // and remain useful for layout math on their own. Stored
            // as-is, uninterpreted.
            const auto firstComma = value.find(',');
            std::string parsedDeviceClass;
            int parsedWidth = 0;
            int parsedHeight = 0;
            try {
                if (firstComma == std::string::npos) throw std::invalid_argument("missing first ','");
                const auto secondComma = value.find(',', firstComma + 1);
                if (secondComma == std::string::npos) throw std::invalid_argument("missing second ','");
                parsedDeviceClass = value.substr(0, firstComma);
                parsedWidth = std::stoi(value.substr(firstComma + 1, secondComma - firstComma - 1));
                parsedHeight = std::stoi(value.substr(secondComma + 1));
            } catch (const std::exception&) {
                util::Logger::instance().debug(
                    "connection {} reported a malformed viewport report '{}' (ignored)",
                    ws->getUserData()->id, value);
                return;
            }
            ws->getUserData()->reportedDeviceClass = std::move(parsedDeviceClass);
            ws->getUserData()->viewportWidth = parsedWidth;
            ws->getUserData()->viewportHeight = parsedHeight;
            if (viewportChangedHandler) invokeGuarded("onViewportChanged() handler", viewportChangedHandler);
            return;
        }

        if (!eventRouter.dispatch(target, eventName, value)) {
            util::Logger::instance().debug(
                "connection {} reported '{}' on unregistered target '{}' (ignored)",
                ws->getUserData()->id, eventName, target);
        }
    }

    /// WebSocketBehavior::drain handler: fired by uWS when a connection's
    /// send buffer has shrunk enough to accept more writes. Currently just
    /// logged, as the counterpart to the backpressure warning in
    /// SessionRegistry::broadcast.
    void onDrain(Socket* ws) {
        util::Logger::instance().info(
            "connection {} drained ({} bytes still buffered)",
            ws->getUserData()->id, ws->getBufferedAmount());
    }

    /// WebSocketBehavior::close handler: stops tracking the connection in
    /// `registry` so future broadcasts skip it. Fired both for
    /// client-initiated disconnects and for the sockets uWS closes as part
    /// of shutdownOnLoop()'s `app_->close()` call.
    void onClose(Socket* ws, int code, std::string_view reason) {
        util::Logger::instance().info(
            "connection {} closed (code {}, {})", ws->getUserData()->id, code, reason);
        registry.remove(ws);
        totalConnectionsClosed += 1;
        for (const auto& handler : connectionsChangedHandlers) {
            invokeGuarded("onConnectionsChanged() handler", handler);
        }
    }

    /// Pushes the tick count via broadcastText(). Always runs on the
    /// event-loop thread -- onListen() wraps the TickBroadcaster callback
    /// in `defer` specifically so this never runs on its thread.
    /// @param tick  The 1-based tick count from TickBroadcaster.
    void broadcastTick(std::uint64_t tick) {
        broadcastText("#counter", std::to_string(tick));
    }

    /// The actual shutdown work, run via `defer` from requestStop().
    /// Stops every ticker (this Server's own plus every runEvery()
    /// registration), then `app->close()`, which closes the listen
    /// socket and every open WebSocket, firing each onClose(). Once
    /// nothing is left open, `app->run()` (blocked in run() on the
    /// caller's thread) returns on its own.
    void shutdownOnLoop() {
        util::Logger::instance().info("shutting down");
        if (ticker) ticker->stop();
        for (auto& appTicker : scheduledTickers) {
            appTicker->stop();
        }
        app->close();
    }

    /// This server's own copy of the resolved settings, captured at
    /// construction time.
    lumina::config::ServerConfig config;
    /// Contents of `staticRoot/index.html`, read once at construction and
    /// served verbatim for every `GET /`.
    std::string indexHtml;
    /// The default-widget `<style>` block extracted from `indexHtml` once
    /// at construction -- see extractStyleBlock() -- and reused by
    /// renderPage() so a standalone one-shot page looks consistent with
    /// the reactive page's own default widget styling.
    std::string defaultWidgetCss;
    /// Every pageId passed to registerPage() so far -- a duplicate-
    /// registration guard only; renderPageAll()/renderPageOn() filter by
    /// pageId equality alone and don't consult this.
    std::unordered_set<std::string> registeredPageIds;
    /// The uWS app itself. `std::optional` because `App`'s constructor
    /// arguments differ between the SSL and non-SSL cases (TLS needs
    /// `SocketContextOptions`, plain HTTP needs nothing) -- see the
    /// constructor body for the `if constexpr` that picks one.
    std::optional<App> app;
    /// Tracks every currently-open WebSocket connection for broadcast.
    SessionRegistry<SSL> registry;
    /// Drives the once-per-`tickInterval` broadcast; null until onListen()
    /// creates and starts it.
    std::unique_ptr<TickBroadcaster> ticker;
    /// One TickBroadcaster per runEvery() call. Stopped alongside `ticker`
    /// in shutdownOnLoop().
    std::vector<std::unique_ptr<TickBroadcaster>> scheduledTickers;
    /// Routes client-reported {"event", "target"} payloads (see
    /// onMessage()) to whatever handler a caller registered via events().
    /// Empty until a caller populates it -- Server itself registers nothing.
    lumina::core::EventRouter eventRouter;
    /// Where (and how to be notified about) a `POST /upload/:id` body
    /// streams to, as registered via onUpload() -- see its own doc
    /// comment and handleUpload().
    struct UploadDestination {
        std::filesystem::path directory;
        UploadCompleteHandler handler;
    };
    /// Empty until a caller populates it, same as eventRouter.
    std::unordered_map<std::string, UploadDestination> uploadDestinations;
    /// Called, in order, from onOpen/onClose -- see onConnectionsChanged().
    /// A Server hosting several registerPage()'d pages typically has one
    /// entry per page's renderPageOn() call.
    std::vector<std::function<void()>> connectionsChangedHandlers;
    /// Called from onMessage()'s viewport handling -- see
    /// onViewportChanged(). No-op until a caller registers one.
    std::function<void()> viewportChangedHandler;
    /// Called from configureRoutes()'s `upgrade` handler -- see
    /// onConnectionAttempt(). No-op (never rejects) until registered.
    std::function<bool(std::string_view, std::string_view)> connectionAttemptHandler;
    /// Per-connection diff baselines for renderAll() -- see its doc
    /// comment. Stays empty if a caller never calls renderAll(), e.g.
    /// responsive_example.cpp, which maintains its own equivalent map.
    std::unordered_map<std::uint64_t, lumina::core::VNode> previousTreeByConnection;

    /// The event-loop thread's `uWS::Loop*`, captured in onListen(). Used
    /// by requestStop() and the tick callback to cross back onto this
    /// thread via `defer`. Null until listening starts. `std::atomic`
    /// since it's written on the event-loop thread but read from
    /// TickBroadcaster's thread and from whatever thread calls
    /// requestStop()/defer().
    std::atomic<uWS::Loop*> loop = nullptr;
    /// Set by onListen(); `true` iff the bind in run() actually succeeded.
    bool listening = false;
    /// Guards requestStop() against doing its work more than once.
    std::atomic<bool> stopRequested{false};
    /// Source of unique, monotonically increasing connection IDs handed out
    /// in onOpen().
    std::atomic<std::uint64_t> nextConnectionId{1};

    /// Wall-clock time this Server was constructed -- see stats()'s
    /// "uptime".
    std::chrono::system_clock::time_point startedAt = std::chrono::system_clock::now();
    /// Every connection ever opened/closed over this Server's lifetime --
    /// unlike registry.size() (currently open), distinguishes 5 stable
    /// connections from 500 that churned down to the same count of 5.
    std::uint64_t totalConnectionsAccepted = 0;
    std::uint64_t totalConnectionsClosed = 0;
    /// Inbound traffic lifetime totals, counted in onMessage(). Outbound
    /// totals live on `registry` (SessionRegistry::totalMessagesSent()/
    /// totalBytesSent()), where the actual `ws->send()` calls happen.
    std::uint64_t totalMessagesReceived = 0;
    std::uint64_t totalBytesReceived = 0;
};

} // namespace lumina::net
