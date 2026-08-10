#pragma once

#include "lumina/config/ServerConfig.hpp"
#include "lumina/core/Diff.h"
#include "lumina/core/EventBinding.h"
#include "lumina/core/EventRouter.h"
#include "lumina/net/PerSocketData.hpp"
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
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <vector>
#include <string>
#include <string_view>

namespace lumina::net {

/// Owns one uWS App -- either plain HTTP/WS (`SSL = false`) or TLS
/// HTTPS/WSS (`SSL = true`) -- plus the session registry and tick
/// broadcaster wired to it. Serves exactly one static page (`GET /`) and
/// one WebSocket route (`/ws`) that broadcasts a tick patch to every
/// connected client. One instance per process; not copyable or movable.
///
/// `SSL` is resolved once by the caller (see ServerConfig::resolveSsl and
/// main.cpp) and fixes, at compile time, which concrete uWS type (`App` vs
/// `SSLApp`) every member of this class is built around -- there is no
/// runtime branch anywhere in this file on whether TLS is in use; that
/// question is answered entirely by which template instantiation you're
/// looking at.
///
/// @par Threading model
/// Everything in this class runs on the single uWS event-loop thread that
/// calls run() -- all the on*() handlers, configureRoutes(), and
/// shutdownOnLoop(). The one exception is TickBroadcaster's own background
/// thread. Two entry points are reachable from other threads:
/// requestStop() (typically called from a signal-watcher thread) and the
/// tick callback registered in onListen() (called from TickBroadcaster's
/// thread). Both cross over via `loop_->defer(...)` rather than touching
/// `app_` or a `Socket*` directly, because uWS sockets are not thread-safe.
template <bool SSL>
class Server {
public:
    /// The concrete uWS app type for this instantiation: `uWS::SSLApp` when
    /// `SSL` is true, `uWS::App` otherwise.
    using App = std::conditional_t<SSL, uWS::SSLApp, uWS::App>;
    /// The concrete WebSocket pointer type this server's handlers receive.
    using Socket = uWS::WebSocket<SSL, true, PerSocketData>;

    /// Constructs the app (with TLS options if `SSL`), reads the static
    /// page into memory, sets the logger's level from `config`, and
    /// registers all routes. Does not bind a port or start accepting
    /// connections -- call run() for that.
    ///
    /// @param config  Fully-resolved, already-validated settings (typically
    ///        produced by ConfigLoader::load followed by a call to
    ///        ServerConfig::resolveSsl to pick this template's `SSL` value).
    ///        Stored by value; this Server owns its own copy.
    /// @param appHtml  Pre-rendered HTML to splice into the static page in
    ///        place of the `<!--LUMINA_APP-->` placeholder comment (see
    ///        www/index.html). Typically the output of building a
    ///        lumina::layouts/lumina::widgets tree and calling
    ///        `.build().getOutput()` on the root -- see buildDemoUi() in
    ///        main.cpp. Left empty, the placeholder comment is simply
    ///        removed and the page renders with no widget content; Server
    ///        itself has no opinion on what UI a caller wants to show, it
    ///        only knows how to serve whatever HTML it's handed.
    /// @throws std::runtime_error if `config.staticRoot`/index.html can't be
    ///         opened. Construction with an SSL cert/key that can't be read
    ///         by OpenSSL will fail inside uWS itself when `SSL` is true --
    ///         callers are expected to have already confirmed the cert/key
    ///         exist via ServerConfig::resolveSsl before reaching this
    ///         constructor.
    // NOTE: the parameter is deliberately named `serverConfig`, not
    // `config` -- naming it `config` would shadow the member of the same
    // name for the rest of this constructor's body (parameters hide
    // same-named members in C++ name lookup), so every later `config.foo`
    // below would silently read the moved-from parameter instead of
    // `this->config`. That exact bug shipped here once already: it made
    // SSL construction read an empty cert/key path from the moved-from
    // parameter, which OpenSSL failed on silently, which surfaced as a
    // misleading "port already in use" error from run() -- nothing about
    // the failure pointed at the real cause. Don't reintroduce the collision.
    explicit Server(lumina::config::ServerConfig serverConfig, std::string appHtml = {})
        : config(std::move(serverConfig)),
          indexHtml(loadIndexHtml(config.staticRoot, appHtml)) {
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
    /// blocking until requestStop() causes it to drain (see
    /// shutdownOnLoop()). Must be called from the thread that constructed
    /// this Server -- uWS's event loop is thread-confined.
    ///
    /// @throws std::runtime_error if the bind fails (e.g. the port is
    ///         already in use). This is detected after `app_->run()`
    ///         returns, by checking whether onListen() ever saw a non-null
    ///         listen token -- uWS itself does not throw on a failed bind.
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

    /// Requests a graceful shutdown: thread-safe and idempotent (only the
    /// first call has any effect). Marshals the actual work onto the
    /// event-loop thread via `loop_->defer`, so it's safe to call from a
    /// signal-watcher thread while run() is blocked on another thread.
    /// Returns immediately; the actual shutdown happens asynchronously and
    /// is complete once run() returns. See runWithSignalHandling() for a
    /// ready-made SIGINT/SIGTERM-to-requestStop() wiring, if that's all a
    /// caller's signal handling needs to do.
    void requestStop() {
        if (!loop || stopRequested.exchange(true)) return;
        loop->defer([this] { shutdownOnLoop(); });
    }

    /// Marshals `fn` onto the event-loop thread and returns immediately --
    /// the same `loop->defer` hop requestStop() and TickBroadcaster's own
    /// callback already use, exposed here for application code that wants
    /// it too. This is what makes a timer-driven widget (a live chart fed
    /// by its own background thread, say) possible without reaching into
    /// Server internals: spin a plain std::thread or TickBroadcaster,
    /// mutate no State<T> directly from it, and instead call
    /// `server.defer([&]{ state.set(...); server.renderAll(build); })` --
    /// the mutation and the render both happen on the event-loop thread,
    /// same as every other State<T> subscriber, so nothing about the
    /// existing single-threaded rendering model is violated.
    ///
    /// Thread-safe and non-blocking: safe to call from any thread, and
    /// this call itself never touches a socket or runs `fn` inline, so it
    /// costs the caller only a queue push. A no-op (fn is dropped, not
    /// queued) if called before the server starts listening -- there is
    /// no loop yet to defer onto, mirroring requestStop()'s own "no loop
    /// yet" no-op above rather than blocking the caller until one exists.
    ///
    /// @warning `fn` itself still runs ON the event-loop thread once
    /// delivered, so it's held to the same rule every uWS handler already
    /// is: keep it cheap (a State<T> mutation plus a renderAll() call is
    /// the intended shape). Deferring the *call* is thread-safe and free;
    /// it doesn't make the *work* free -- something slow here blocks
    /// every connection's messages exactly like a slow event handler
    /// would, so a fast timer tick doing real work (not just this) is the
    /// caller's own budget to manage, the same way it already is for any
    /// EventRouter handler.
    void defer(std::function<void()> fn) {
        if (!loop) return;
        loop->defer(std::move(fn));
    }

    /// Registers `fn` to run repeatedly, every `interval`, always on the
    /// event-loop thread -- the packaged-up equivalent of constructing a
    /// TickBroadcaster by hand and wrapping every call in defer()
    /// yourself (see defer()'s own doc comment for why that hop
    /// matters), except here the hop is baked in rather than left as a
    /// step a call site has to remember. That's the actual point of this
    /// method: not saving the ~5 lines a hand-rolled TickBroadcaster
    /// costs, but making "forgot to defer() and touched state/sockets
    /// from the wrong thread" impossible to write in the first place --
    /// see live_chart_example.cpp/live_log_example.cpp/
    /// notification_example.cpp (git history, pre-runEvery()) for what
    /// that hand-rolled version looked like three times over.
    ///
    /// Safe to call any time after this Server is constructed, including
    /// before run() -- same as TickBroadcaster's own start(): any ticks
    /// that fire before this Server is actually listening simply find no
    /// `loop` yet (see defer()'s own no-op-before-listening note) and are
    /// silently dropped.
    ///
    /// Each call creates and owns its own background thread (its own
    /// TickBroadcaster) -- simplest correct thing, not the cheapest: a
    /// handful of sleeping threads costs nothing worth optimizing away at
    /// the scale this framework targets (a Lumina app with a dozen live
    /// widgets, each on its own interval, is still a dozen threads doing
    /// essentially nothing between ticks), and multiplexing several
    /// different intervals onto one shared thread would trade that
    /// non-problem for a small scheduler nobody asked for. Every ticker
    /// registered this way is stopped as part of this Server's own
    /// shutdown (see shutdownOnLoop()) -- unlike a ticker an application
    /// constructs and holds itself, there is no shutdown-ordering
    /// question left to the caller.
    void runEvery(std::chrono::milliseconds interval, std::function<void()> fn) {
        auto appTicker = std::make_unique<TickBroadcaster>(
            interval, [this, fn](std::uint64_t) { defer(fn); });
        appTicker->start();
        scheduledTickers.push_back(std::move(appTicker));
    }

    /// Convenience over run(): installs SIGINT/SIGTERM handlers for the
    /// duration of the call, so Ctrl-C (or `kill`/`systemctl stop`, etc.)
    /// triggers the same graceful drain requestStop() always did, then
    /// calls run().
    ///
    /// This exists purely to eliminate boilerplate, not because Server
    /// needs it: `std::signal` registers a *process-wide* handler, which a
    /// bare Server has no business claiming on its own -- an application
    /// that embeds Server as one piece of a larger process (one that
    /// already owns SIGINT/SIGTERM to coordinate shutdown across more than
    /// just this Server) should keep calling run() directly and wire its
    /// own signal handling into requestStop() instead. That path still
    /// works exactly as before; this method is additive, not a
    /// replacement. Reach for this one when a signal handler's only job
    /// would be "stop this Server" -- true for essentially every
    /// standalone example/demo, which is why every example in examples/
    /// uses it.
    ///
    /// The mechanism is the same one this replaces by hand: a
    /// function-local `static std::atomic<bool>` (the only kind of state a
    /// signal handler may touch -- see below), a signal handler that does
    /// nothing but set it, and a watcher thread that polls it and calls
    /// requestStop() once it's set. requestStop() itself is *not* called
    /// directly from the signal handler, because it isn't async-signal-safe
    /// -- it calls into `loop->defer`, which allocates and takes a lock
    /// under the hood, and POSIX only guarantees a small, fixed set of
    /// operations are safe to run inside a signal handler (a lock-free
    /// atomic store is one of them; heap allocation and mutexes are not).
    /// The watcher thread is what's actually allowed to call requestStop();
    /// the signal handler's only job is telling it to.
    ///
    /// `static` (not a member) because a signal handler is a plain
    /// `void(*)(int)` function pointer -- it cannot capture `this`, so it
    /// has no way to reach a *particular* Server instance. That's fine
    /// here: Server is documented as one instance per process (see this
    /// class's own doc comment), so "the Server this process is running"
    /// is unambiguous, and a function-local static is reset fresh on each
    /// call regardless.
    void runWithSignalHandling() {
        static std::atomic<bool> stopSignalReceived{false};
        stopSignalReceived.store(false, std::memory_order_relaxed);

        // A plain, non-capturing lambda decays to a function pointer, and
        // may still reference `stopSignalReceived` above despite not
        // capturing it -- that's only possible because the variable has
        // static storage duration, not because of anything special about
        // the lambda; the same rule that lets a free function reference a
        // file-scope global lets this one reference a function-local
        // static.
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

    /// The event router client-reported events are dispatched through --
    /// see onMessage(). Exposed so a caller can register handlers (typically
    /// right after construction, before calling run()) via
    /// `server.events().on(targetId, eventName, handler)`. Server owns no
    /// opinion on what handlers get registered; wiring specific widgets to
    /// specific State<T> mutations is application code, not framework code
    /// -- see runServer() in main.cpp for the demo's wiring.
    lumina::core::EventRouter& events() { return eventRouter; }

    /// Receives a completed upload's filename (decoded from the
    /// request's own `X-Lumina-Filename` header -- see handleUpload())
    /// and its full body. Called on the event-loop thread, exactly once
    /// per upload, only after every byte has arrived -- there is no
    /// partial/streaming callback exposed here (see handleUpload()'s own
    /// doc comment for why accumulating the whole body in memory,
    /// bounded by `config.maxUploadBytes`, is this primitive's
    /// deliberate scope limit rather than true disk-streaming).
    ///
    /// `filename` is exactly what the browser reported and is
    /// **untrusted, caller-supplied data** -- the same trust level as
    /// every other string a client reports (see EventRouter::Handler's
    /// own doc comment). It is not sanitized here: a handler that uses
    /// it to build a filesystem path (rather than, say, just displaying
    /// it) must strip directory separators and reject `..` itself --
    /// see fileupload_example.cpp's own sanitizeFilename() for the
    /// reference implementation.
    using UploadHandler = std::function<void(const std::string& filename, std::string data)>;

    /// Registers `handler` to run whenever an upload arrives for
    /// `widgetId` (see `POST /upload/:id` in configureRoutes(), and
    /// FileUpload.h for the widget that targets it). Registering the
    /// same `widgetId` again replaces the previous handler, same as
    /// EventRouter::on() for a given (target, event) -- typically called
    /// once at startup, before run(), the same as events().on().
    /// Uploads to an unregistered id get a plain 404, never silently
    /// dropped.
    void onUpload(std::string widgetId, UploadHandler handler) {
        uploadHandlers[std::move(widgetId)] = std::move(handler);
    }

    /// @return A snapshot of every currently-open connection -- see
    ///         SessionRegistry::snapshot(). Cheap enough to call from a
    ///         render function on every re-render (see onConnectionsChanged
    ///         below); it's a handful of pointer-chases and copies, not a
    ///         network round trip.
    std::vector<lumina::net::ConnectionInfo> connections() const { return registry.snapshot(); }

    /// Registers `handler` to be called, on the event-loop thread, every
    /// time a connection opens or closes -- i.e. every time connections()'s
    /// result would differ from last time. Application code that wants to
    /// display live connection info (e.g. the demo's "Connections" Table)
    /// uses this the same way it uses a State<T> subscriber: react by
    /// re-rendering. Only one handler is kept; registering a second
    /// replaces the first, same as EventRouter::on for a given (target,
    /// event) pair.
    void onConnectionsChanged(std::function<void()> handler) {
        connectionsChangedHandler = std::move(handler);
    }

    /// Registers `handler` to be called whenever any connection reports a
    /// new viewport width (see onMessage()'s special-cased "viewport"
    /// handling). Deliberately the same no-argument shape as
    /// onConnectionsChanged() rather than passing the new width through --
    /// a handler that cares about a specific connection's width reads it
    /// back out of connections() (ConnectionInfo::viewportWidth), the same
    /// place it would look for connectedSince. This keeps "something about
    /// connections changed, go re-render" as one consistent pattern rather
    /// than a different callback shape per field that can change.
    void onViewportChanged(std::function<void()> handler) {
        viewportChangedHandler = std::move(handler);
    }

    /// Broadcasts a `{"op":"setText","target":target,"value":value}` patch
    /// to every connected client -- the same minimal patch schema
    /// broadcastTick() already uses for the Phase 0 demo counter. This is a
    /// deliberate stand-in for the general diff-driven patch broadcast a
    /// later phase's diff engine will replace it with: today, anything that
    /// wants to push an update to clients (typically a State<T> subscriber)
    /// calls this directly with the one node it knows changed, rather than
    /// re-rendering and diffing a whole component tree.
    ///
    /// @warning Like every method that touches `registry`, this must only
    /// be called from the event-loop thread. In the current wiring that's
    /// automatically true: State<T> subscribers only run synchronously
    /// inside whatever called set()/update(), and the only code that
    /// mutates the demo's State<T> is an EventRouter handler invoked from
    /// onMessage(), which uWS always calls on the event-loop thread. A
    /// subscriber driven by anything else (a timer, another thread) would
    /// need to hop over via `Loop::defer` first, the same way
    /// TickBroadcaster's callback does.
    void broadcastText(std::string_view target, std::string_view value) {
        const nlohmann::json patch{{"op", "setText"}, {"target", target}, {"value", value}};
        registry.broadcast(patch.dump());
    }

    /// Serializes `patches` (typically the output of lumina::core::diffTrees)
    /// as one JSON array and broadcasts it in a single WebSocket message --
    /// every op from one re-render goes out as one round trip, not one
    /// message per op. A no-op (no message sent at all, not even an empty
    /// array) when `patches` is empty, so a re-render that produced no
    /// actual change costs nothing.
    /// @warning Same event-loop-thread-only rule as broadcastText() --
    /// see its doc comment.
    void broadcastPatches(const std::vector<lumina::core::PatchOp>& patches) {
        if (patches.empty()) return;
        nlohmann::json batch = nlohmann::json::array();
        for (const auto& patch : patches) {
            batch.push_back(lumina::core::toJson(patch));
        }
        registry.broadcast(batch.dump());
    }

    /// Same as broadcastPatches(), but to exactly one connection --
    /// SessionRegistry::sendTo()'s counterpart to registry.broadcast(). For
    /// content that genuinely differs per connection (see the demo's
    /// per-connection Responsive rendering in main.cpp), where sending the
    /// same patch batch to everyone would be actively wrong, not just
    /// wasteful.
    /// @warning Same event-loop-thread-only rule as broadcastPatches().
    void sendPatchesTo(std::uint64_t connectionId, const std::vector<lumina::core::PatchOp>& patches) {
        if (patches.empty()) return;
        nlohmann::json batch = nlohmann::json::array();
        for (const auto& patch : patches) {
            batch.push_back(lumina::core::toJson(patch));
        }
        registry.sendTo(connectionId, batch.dump());
    }

    /// Rebuilds the UI tree via `build` and sends each connection whatever
    /// patches turn it from what that connection last received into the
    /// new tree -- the general-purpose counterpart to a hand-written
    /// per-connection render loop (see main.cpp's runServer(), which still
    /// writes one out by hand because it personalizes the tree per
    /// connection via DeviceClass; renderAll() is for the common case
    /// where every connection sees the identical tree). Typical wiring:
    ///
    ///   auto buildUi = [&] { return /* ...build() a tree... */; };
    ///   clickCount.subscribe([&](int) { server.renderAll(buildUi); });
    ///   server.onConnectionsChanged([&] { server.renderAll(buildUi); });
    ///   server.run();
    ///
    /// See renderOn() below for a convenience that wires exactly this
    /// pair (and scales to more than one State<T>) in a single call, for
    /// when spelling it out by hand for every state gets repetitive.
    ///
    /// `build` is called exactly once per renderAll() call, not once per
    /// connection -- the one resulting tree is diffed independently
    /// against each connection's own last-received baseline, so a
    /// connection that joined after the previous render still gets a
    /// correct "replace everything" patch batch (diffed against its
    /// default-constructed, empty baseline) rather than silently missing
    /// whatever it missed.
    /// @warning Same event-loop-thread-only rule as broadcastPatches() --
    /// see its doc comment.
    void renderAll(const std::function<lumina::core::VNode()>& build) {
        const auto activeConnections = connections();
        const lumina::core::VNode newTree = build();

        for (const auto& connection : activeConnections) {
            auto& previous = previousTreeByConnection[connection.id];
            const auto patches = lumina::core::diffTrees(previous, newTree);
            sendPatchesTo(connection.id, patches);
            previous = newTree;
        }

        // Drop diff baselines for connections that have since closed --
        // otherwise this map grows for the lifetime of the process, one
        // stale VNode per connection that will never reconnect. Same
        // pruning main.cpp's own hand-written renderAll() already does.
        std::erase_if(previousTreeByConnection, [&activeConnections](const auto& entry) {
            return std::ranges::none_of(
                activeConnections, [&entry](const auto& c) { return c.id == entry.first; });
        });
    }

    /// Convenience that wires up the two calls a renderAll()-based app
    /// almost always needs together -- purely additive, not a
    /// replacement: onConnectionsChanged()/State<T>::subscribe() remain
    /// fully supported and equally valid on their own, and this just
    /// saves writing out the same pair by hand once per State<T> an app
    /// has. Equivalent to:
    ///
    ///   onConnectionsChanged([&] { renderAll(build); });
    ///   states1.subscribe([&](const auto&) { renderAll(build); });
    ///   states2.subscribe([&](const auto&) { renderAll(build); });
    ///   ...
    ///
    /// `onConnectionsChanged` is what makes a newly-opened connection get
    /// a correct, current render instead of whatever static HTML was
    /// baked in at construction time (see renderAll()'s own doc comment
    /// for exactly why a fresh connection needs this); each `states...`
    /// subscription is what turns a State<T> mutation into a re-render at
    /// all. Reach for the explicit, spelled-out form instead when you
    /// want to see (or vary) exactly what triggers a render for a given
    /// State<T> -- e.g. only some states should trigger a render, or
    /// different states should drive different rebuild functions.
    /// @warning Same event-loop-thread-only rule as renderAll() --
    /// see its doc comment. Also note: only registers, doesn't render --
    /// same as writing the calls out by hand, this doesn't render once
    /// immediately, since the initial page already came from the static
    /// HTML this Server was constructed with.
    template <typename... States>
    void renderOn(std::function<lumina::core::VNode()> build, States&... states) {
        onConnectionsChanged([this, build] { renderAll(build); });
        (states.subscribe([this, build](const auto&) { renderAll(build); }), ...);
    }

private:
    /// Reads `staticRoot/index.html` fully into memory and, if `appHtml` is
    /// non-empty, splices it in place of the first `<!--LUMINA_APP-->`
    /// comment. Called once from the constructor so every `GET /` response
    /// can be served from a std::string already in hand, with no
    /// per-request disk I/O and no per-request re-rendering -- this is a
    /// one-shot substitution at startup, not a templating engine.
    /// @throws std::runtime_error if the file can't be opened.
    static std::string loadIndexHtml(const std::string& staticRoot, const std::string& appHtml) {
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
        return html;
    }

    /// Registers the three routes this server exposes: `GET /` (serves
    /// the cached `indexHtml`), `POST /upload/:id` (see handleUpload()),
    /// and the `/ws` WebSocket upgrade (wired to onOpen/onMessage/
    /// onDrain/onClose). Called once from the constructor. See the
    /// accompanying design notes for why the WebSocketBehavior fields
    /// are set one-by-one rather than via designated initializers, and
    /// why `typename ... template ...` is required here.
    void configureRoutes() {
        app->get("/", [this](auto* res, auto* /*req*/) {
            res->writeHeader("Content-Type", "text/html; charset=utf-8");
            res->end(indexHtml);
        });

        app->post("/upload/:id", [this](auto* res, auto* req) { handleUpload(res, req); });

        typename App::template WebSocketBehavior<PerSocketData> behavior;
        behavior.maxPayloadLength = 16 * 1024;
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

    /// Percent-decodes a `%XX`-escaped string (e.g. what
    /// `encodeURIComponent()` produces client-side for the
    /// `X-Lumina-Filename` header -- see handleUpload()) -- raw HTTP
    /// header values can't carry arbitrary bytes (no control characters,
    /// effectively ASCII-only in practice), so a filename with anything
    /// outside that range has to travel percent-encoded and be decoded
    /// back out here. Malformed escapes (a trailing `%`, or `%` not
    /// followed by two hex digits) are left as literal characters rather
    /// than rejected -- the same "don't crash on a malformed value from
    /// an untrusted client" stance EventRouter::dispatch takes for an
    /// unregistered target.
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

    /// `POST /upload/:id` -- accepts the *raw* request body as one
    /// file's bytes (not `multipart/form-data`: a modern browser can
    /// hand a `File` straight to `fetch`/`XMLHttpRequest` as the body
    /// with no extra encoding step, so there is no boundary/part parsing
    /// to implement here at all -- see www/index.html's own upload doc
    /// comment for the client half of this choice), streamed in via
    /// uWS's own `onData(chunk, isLast)` the same way its own
    /// EchoBody.cpp example accumulates a body, and handed whole to
    /// whatever handler onUpload() registered for `:id` once the last
    /// chunk arrives.
    ///
    /// Two independent size checks, not one: `Content-Length` (when the
    /// client sends one, which every `File`-bodied XHR/fetch does) is
    /// checked once up front so an oversized upload is rejected with a
    /// 413 before a single byte of body is even read; the running total
    /// is *also* checked as chunks arrive, as the backstop for a request
    /// with no trustworthy `Content-Length` (chunked transfer-encoding)
    /// -- a client can't bypass the cap simply by omitting the header.
    ///
    /// Deliberately accumulates the whole body in memory rather than
    /// streaming it to disk as chunks arrive -- true disk-streaming
    /// needs backpressure handling (uWS's own `onWritable`/pause dance)
    /// that's a meaningfully bigger lift than this primitive's own
    /// scope; `config.maxUploadBytes` (see ServerConfig.hpp) is what
    /// keeps "accumulate it all in memory" a reasonable choice rather
    /// than an unbounded one. A caller that genuinely needs
    /// multi-hundred-MB uploads should treat that as its own, separate
    /// piece of work, not something this primitive already promises.
    void handleUpload(uWS::HttpResponse<SSL>* res, uWS::HttpRequest* req) {
        const std::string widgetId(req->getParameter("id"));
        const auto handlerIt = uploadHandlers.find(widgetId);
        if (handlerIt == uploadHandlers.end()) {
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

        const std::string filename = decodeUriComponent(req->getHeader("x-lumina-filename"));
        // Captured by value, not by reference to `handlerIt` -- `req`
        // (and anything derived from it, including `handlerIt`) is only
        // valid for the duration of this call, but onData's callback
        // fires later, asynchronously, as the event loop delivers more
        // of the body.
        const UploadHandler handler = handlerIt->second;
        const std::uint64_t maxBytes = config.maxUploadBytes;

        auto buffer = std::make_shared<std::string>();
        auto rejected = std::make_shared<bool>(false);
        res->onData([res, buffer, rejected, maxBytes, filename, handler](std::string_view chunk, bool isLast) {
            if (*rejected) return;
            buffer->append(chunk);
            if (buffer->size() > maxBytes) {
                *rejected = true;
                res->writeStatus("413 Payload Too Large")->end("upload exceeds maxUploadBytes");
                return;
            }
            if (isLast) {
                handler(filename, std::move(*buffer));
                res->end("ok");
            }
        });
        res->onAborted([]() {
            // A client disconnecting mid-upload is a normal outcome, not
            // an error to log -- the partial `buffer`/`rejected` shared
            // state simply goes out of scope once this response object
            // does, and `handler` never runs for an aborted upload. uWS
            // requires *some* onAborted handler to be registered even
            // when there's nothing to do (see its own HttpResponse.h) --
            // omitting it risks a dangling response object.
        });
    }

    /// Logs the address(es) this server can actually be reached at, once,
    /// right after a successful bind. `config.host` is echoed verbatim when
    /// it's a specific address the caller chose deliberately, but
    /// "0.0.0.0" ("all interfaces") isn't something anyone can type into a
    /// browser, so that case is special-cased: log 127.0.0.1 for local
    /// access plus every other machine-local IPv4 address (see
    /// util::localIPv4Addresses) so other devices on the same network know
    /// where to point their browser too.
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

        loop = uWS::Loop::get();
        logListeningAddresses();

        ticker = std::make_unique<TickBroadcaster>(config.tickInterval, [this](std::uint64_t tick) {
            // Cross-thread hop: this lambda runs on TickBroadcaster's thread
            // and must never touch a socket. defer() marshals the real work
            // back onto the loop thread.
            loop->defer([this, tick] { broadcastTick(tick); });
        });
        ticker->start();
    }

    /// WebSocketBehavior::open handler: assigns the connection its ID and
    /// connectedSince, and starts tracking it in `registry`. Runs on the
    /// event-loop thread.
    void onOpen(Socket* ws) {
        ws->getUserData()->id = nextConnectionId.fetch_add(1);
        ws->getUserData()->connectedSince = std::chrono::system_clock::now();
        registry.add(ws);
        util::Logger::instance().info(
            "connection {} opened ({} active)", ws->getUserData()->id, registry.size());
        if (connectionsChangedHandler) connectionsChangedHandler();
    }

    /// WebSocketBehavior::message handler. Parses `{"event": ..., "target":
    /// ...}` and routes it through `eventRouter`. The client is never
    /// trusted: malformed JSON, missing fields, and events for an
    /// unregistered target are all expected, safely-ignored outcomes
    /// (logged at debug level) rather than anything that reaches a crash --
    /// carried over from Phase 0's "never trust client input" stance, just
    /// applied to a real parser now instead of discarding everything.
    void onMessage(Socket* ws, std::string_view message) {
        nlohmann::json payload;
        try {
            payload = nlohmann::json::parse(message);
        } catch (const nlohmann::json::parse_error&) {
            util::Logger::instance().debug(
                "connection {} sent non-JSON payload ({} bytes, ignored)",
                ws->getUserData()->id, message.size());
            return;
        }

        // .value(key, default) rather than .at(key): a missing field should
        // fall through to the empty-string check below, not throw.
        const auto eventName = payload.value("event", std::string{});
        const auto target = payload.value("target", std::string{});
        if (eventName.empty() || target.empty()) {
            util::Logger::instance().debug(
                "connection {} sent an event payload missing event/target (ignored)",
                ws->getUserData()->id);
            return;
        }

        // The client always sends `value` as either a JSON string or JSON
        // null (see www/index.html) -- never a bare number/bool -- so this
        // check is enough to safely default to "" rather than risk
        // .value<string>() throwing on a null. Widgets that don't report a
        // value (a plain Button click) simply hand handlers an empty string.
        const std::string value =
            (payload.contains("value") && payload["value"].is_string())
                ? payload["value"].get<std::string>()
                : std::string{};

        // Special-cased ahead of EventRouter, not registered through it:
        // this needs `ws` itself (to know *which* connection reported the
        // width and record it on that connection's own PerSocketData),
        // which EventRouter's (targetId, eventName, value) signature has
        // no way to carry. Every other event -- including ones with a
        // synthetic non-widget target like this one's "__client__" -- goes
        // through EventRouter as usual; this is the one exception, and
        // only because it's fundamentally a per-connection fact, not an
        // application-level occurrence.
        if (target == "__client__" && eventName == "viewport") {
            try {
                ws->getUserData()->viewportWidth = std::stoi(value);
            } catch (const std::exception&) {
                util::Logger::instance().debug(
                    "connection {} reported a malformed viewport width '{}' (ignored)",
                    ws->getUserData()->id, value);
                return;
            }
            if (viewportChangedHandler) viewportChangedHandler();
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
        if (connectionsChangedHandler) connectionsChangedHandler();
    }

    /// Pushes the tick count out via broadcastText(). Always runs on the
    /// event-loop thread -- see onListen(), which wraps the TickBroadcaster
    /// callback in `loop_->defer` specifically so this function (and
    /// therefore broadcastText, and therefore every `Socket*` it touches
    /// transitively via registry) never runs on TickBroadcaster's thread.
    /// @param tick  The 1-based tick count from TickBroadcaster.
    void broadcastTick(std::uint64_t tick) {
        broadcastText("#counter", std::to_string(tick));
    }

    /// The actual shutdown work, always run on the event-loop thread via
    /// `loop_->defer` from requestStop(). Stops every ticker first (this
    /// Server's own, plus every runEvery() registration -- so no new
    /// ticks, from any of them, are scheduled once sockets start
    /// closing), then calls `app_->close()`, which closes the listen
    /// socket and every open WebSocket under this app -- firing each
    /// one's onClose() in turn. Once nothing is left open, `app_->run()`
    /// (still blocked in run() on the caller's thread) returns on its
    /// own; no manual loop-breaking is needed.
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
    /// One TickBroadcaster per runEvery() call -- see its own doc
    /// comment for why one thread per registration, not a shared
    /// scheduler. Stopped alongside `ticker` in shutdownOnLoop(), so an
    /// application never has to manage their lifetime itself the way it
    /// would a hand-rolled TickBroadcaster of its own.
    std::vector<std::unique_ptr<TickBroadcaster>> scheduledTickers;
    /// Routes client-reported {"event", "target"} payloads (see
    /// onMessage()) to whatever handler a caller registered via events().
    /// Empty until a caller populates it -- Server itself registers nothing.
    lumina::core::EventRouter eventRouter;
    /// Routes a completed `POST /upload/:id` body to whatever handler a
    /// caller registered via onUpload() -- see its own doc comment and
    /// handleUpload(). Empty until a caller populates it, same as
    /// eventRouter.
    std::unordered_map<std::string, UploadHandler> uploadHandlers;
    /// Called from onOpen/onClose after registry is updated -- see
    /// onConnectionsChanged(). Empty (no-op) until a caller registers one.
    std::function<void()> connectionsChangedHandler;
    /// Called from onMessage()'s special-cased viewport handling -- see
    /// onViewportChanged(). Empty (no-op) until a caller registers one.
    std::function<void()> viewportChangedHandler;
    /// Per-connection diff baselines for renderAll() -- see its doc
    /// comment. Unused (stays empty) if a caller never calls renderAll(),
    /// e.g. main.cpp's demo, which personalizes per connection and so
    /// maintains its own equivalent map instead.
    std::unordered_map<std::uint64_t, lumina::core::VNode> previousTreeByConnection;

    /// The event-loop thread's `uWS::Loop*`, captured in onListen(). Used
    /// by requestStop() and the tick callback to safely cross back onto
    /// this thread via `defer`. Null until listening starts.
    uWS::Loop* loop = nullptr;
    /// Set by onListen(); `true` iff the bind in run() actually succeeded.
    bool listening = false;
    /// Guards requestStop() against doing its work more than once.
    std::atomic<bool> stopRequested{false};
    /// Source of unique, monotonically increasing connection IDs handed out
    /// in onOpen().
    std::atomic<std::uint64_t> nextConnectionId{1};
};

} // namespace lumina::net
