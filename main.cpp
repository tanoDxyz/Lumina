// Lumina's entry point: load config, construct a Server, run it. That's the
// whole framework-side lifecycle every Lumina program needs, regardless of
// what it puts on screen -- so that's all that lives here. No widgets, no
// State<T>, no event handlers: those are application code, not framework
// code, and belong in examples/ instead (see examples/README.md for a
// documented, widget-by-widget gallery built both with the Builder DSL and
// with the explicit .build()/.addChild() style). This file renders an empty
// page on its own -- Server's `appHtml` constructor parameter is left at
// its default -- because it isn't a demo, just the skeleton every demo is
// built on top of.
#include "lumina/config/ConfigLoader.hpp"
#include "lumina/net/Server.hpp"

#include <iostream>

int main(int argc, char** argv) {
    try {
        auto config = lumina::config::ConfigLoader::load(argc, argv);

        // Server<true> (SSLApp) only compiles cleanly when uWebSockets was
        // built against OpenSSL, so this whole branch only exists at all
        // when LUMINA_ENABLE_SSL was on at configure time. resolveSsl()
        // folds kBuiltWithTls into useSsl, so useSsl is never true unless
        // that instantiation is actually safe to link -- see
        // ServerConfig::resolveSsl's own doc comment.
#ifdef LUMINA_SSL_ENABLED
        constexpr bool kBuiltWithTls = true;
#else
        constexpr bool kBuiltWithTls = false;
#endif
        std::string reason;
        const bool useSsl = config.resolveSsl(kBuiltWithTls, reason);
        if (config.ssl.enabled && !useSsl) {
            std::cerr << "warning: SSL requested but unavailable (" << reason
                    << ") -- falling back to plain HTTP\n";
        }

        // runWithSignalHandling() (see its own doc comment in Server.hpp)
        // is a convenience over run(), not a separate code path: it installs
        // SIGINT/SIGTERM handlers for the duration of the call so Ctrl-C
        // (or `kill`, `systemctl stop`, etc.) triggers the same graceful
        // drain requestStop() always did, then blocks in run() exactly as
        // before. It is deliberately opt-in rather than something Server's
        // constructor does on its own -- `std::signal` registers a
        // *process-wide* handler, and a library silently claiming that
        // would fight with a host application that embeds Server as one
        // piece of a larger process with its own shutdown coordination
        // across more than just this Server. This entry point has nothing
        // else in the process to coordinate with, so the convenience is the
        // right call here; an embedding application that does have more to
        // coordinate should call run() directly instead and wire its own
        // signal handling into requestStop(), which remains fully usable on
        // its own for exactly that case.
#ifdef LUMINA_SSL_ENABLED
        if (useSsl) {
            lumina::net::Server<true> server(std::move(config));
            server.runWithSignalHandling();
            return 0;
        }
#endif
        lumina::net::Server<false> server(std::move(config));
        server.runWithSignalHandling();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "fatal: " << error.what() << "\n";
        return 1;
    }
}
