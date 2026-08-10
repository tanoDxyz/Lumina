#pragma once

#include <chrono>
#include <cstdint>
#include <string>

namespace lumina::config {

/// TLS settings for the server. Populated from the config file and/or CLI
/// flags, but never trusted blindly -- see ServerConfig::resolveSsl().
struct SslConfig {
    /// User's intent, not a guarantee. `true` here does not mean the server
    /// will actually run on TLS; see ServerConfig::resolveSsl().
    bool enabled = false;
    /// Path to a PEM certificate file, relative to the working directory
    /// unless absolute. Required (and must exist) for SSL to actually engage.
    std::string certFile;
    /// Path to the matching PEM private key file. Required (and must exist)
    /// for SSL to actually engage.
    std::string keyFile;
    /// Optional passphrase for an encrypted private key. Leave empty if the
    /// key file isn't encrypted.
    std::string passphrase;
};

/// All settings needed to construct and run a Server. Assembled once at
/// startup by ConfigLoader from built-in defaults, an optional JSON config
/// file, and CLI flags (in that precedence order), then handed by value to
/// `Server<SSL>`'s constructor.
struct ServerConfig {
    /// Address to bind to, e.g. "0.0.0.0" for all interfaces or "127.0.0.1"
    /// for local-only.
    std::string host = "0.0.0.0";
    /// TCP port to listen on. Validated to be non-zero by validate().
    std::uint16_t port = 8080;
    /// TLS settings; see SslConfig. Whether they actually take effect is
    /// decided separately by resolveSsl().
    SslConfig ssl;
    /// How often the server broadcasts a tick patch to all connected
    /// clients. Must be positive; checked by validate().
    std::chrono::milliseconds tickInterval{1000};
    /// One of "trace"|"debug"|"info"|"warn"|"error". Checked by validate()
    /// and consumed by lumina::util::logLevelFromString.
    std::string logLevel = "info";
    /// Directory containing the static site (currently just index.html).
    /// Must exist; checked by validate().
    std::string staticRoot = "www";
    /// Hard cap on one upload's body size (see Server::onUpload()), in
    /// bytes. Enforced both from the request's own Content-Length header
    /// (a fast rejection before any body is read, when present) and
    /// against the running total as bytes actually arrive (the backstop
    /// for a request with no Content-Length, e.g. chunked
    /// transfer-encoding) -- see Server::handleUpload()'s own doc
    /// comment. Must be positive; checked by validate().
    std::uint64_t maxUploadBytes = 20 * 1024 * 1024; // 20 MiB

    /// Checks the settings that are either right or wrong on their own,
    /// independent of what the running binary can actually do: port range,
    /// tick interval sign, log level spelling, and whether staticRoot
    /// exists on disk.
    ///
    /// Deliberately does NOT validate the SSL certificate/key -- that's a
    /// "degrade gracefully" concern, not a "fail fast" one, and is handled
    /// separately by resolveSsl() so a missing dev certificate never crashes
    /// the process.
    ///
    /// @throws std::invalid_argument with a human-readable message
    ///         describing the first invalid setting found. Call once, after
    ///         defaults, the config file, and CLI overrides have all been
    ///         merged.
    void validate() const;

    /// Decides whether SSL should actually be used at runtime, given what
    /// this binary was actually compiled with and what's actually on disk.
    /// Checked in order: `ssl.enabled` itself, whether the binary was built
    /// with TLS support at all, whether both cert and key paths are set,
    /// and whether both files exist. The first failing check wins.
    ///
    /// Never throws -- a missing certificate, a missing key, or a binary
    /// built without TLS support are all treated as "run on plain HTTP
    /// instead" rather than a fatal error, so the server still starts even
    /// if the dev certs get moved or deleted.
    ///
    /// @param builtWithTls  Pass `true` iff this binary was compiled with
    ///        `LUMINA_SSL_ENABLED` defined (see CMakeLists.txt).
    /// @param reasonIfDisabled  Set to a human-readable explanation when the
    ///        return value is `false`; left untouched when `true`.
    /// @return `true` if the caller should instantiate `Server<true>`
    ///         (TLS), `false` for `Server<false>` (plain HTTP).
    bool resolveSsl(bool builtWithTls, std::string& reasonIfDisabled) const;
};

} // namespace lumina::config
