#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace lumina::config {

/// TLS settings, from the config file and/or CLI flags. Not trusted
/// blindly -- see ServerConfig::resolveSsl().
struct SslConfig {
    /// User's intent, not a guarantee -- see resolveSsl().
    bool enabled = false;
    /// Path to a PEM certificate file (relative to cwd unless absolute).
    /// Required for SSL to actually engage.
    std::string certFile;
    /// Path to the matching PEM private key file. Required for SSL to
    /// actually engage.
    std::string keyFile;
    /// Optional passphrase if the key file is encrypted.
    std::string passphrase;
};

/// All settings needed to construct and run a Server. Assembled once at
/// startup by ConfigLoader (defaults -> config file -> CLI flags) and
/// passed by value to `Server<SSL>`'s constructor.
struct ServerConfig {
    /// Address to bind to, e.g. "0.0.0.0" (all interfaces) or "127.0.0.1"
    /// (local-only).
    std::string host = "0.0.0.0";
    /// TCP port to listen on. Validated to be non-zero by validate().
    std::uint16_t port = 8080;
    /// TLS settings; see SslConfig. Whether they take effect is decided
    /// by resolveSsl().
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
    /// Hard cap on one upload's body size, in bytes. Enforced from the
    /// Content-Length header when present, and against the running total
    /// as bytes arrive otherwise (e.g. chunked transfer-encoding). Must be
    /// positive; checked by validate().
    std::uint64_t maxUploadBytes = 20 * 1024 * 1024; // 20 MiB

    /// Which remote addresses may open a WebSocket connection. Checked
    /// during the upgrade handshake, so a rejected client gets a plain
    /// HTTP 403. Empty (default) means unrestricted.
    ///
    /// Each entry is matched via lumina::net::isAddressAllowed(): an exact
    /// IP ("127.0.0.1") or an IPv4 CIDR range ("10.0.0.0/24"), detected by
    /// whether it contains '/'. IPv6 CIDR isn't supported. For custom
    /// logic (GeoIP, a DB lookup), use Server::onConnectionAttempt() --
    /// both checks apply independently when both are configured.
    std::vector<std::string> allowedRemoteAddresses;

    /// Checks settings that are right or wrong on their own: port range,
    /// tick interval sign, log level spelling, staticRoot existing on
    /// disk, and each allowedRemoteAddresses CIDR entry being valid.
    ///
    /// Does NOT validate the SSL cert/key -- that's handled separately by
    /// resolveSsl() so a missing dev certificate doesn't crash the process.
    ///
    /// @throws std::invalid_argument describing the first invalid setting.
    ///         Call once, after defaults/config file/CLI are merged.
    void validate() const;

    /// Decides whether SSL should actually run, given what this binary was
    /// built with and what's on disk. Checked in order: `ssl.enabled`,
    /// TLS build support, cert/key paths set, cert/key files exist. First
    /// failing check wins.
    ///
    /// Never throws -- a missing cert/key or a non-TLS build all fall back
    /// to plain HTTP instead of failing the process.
    ///
    /// @param builtWithTls  `true` iff compiled with `LUMINA_SSL_ENABLED`.
    /// @param reasonIfDisabled  Set to a human-readable reason when
    ///        returning `false`; untouched when `true`.
    /// @return `true` to instantiate `Server<true>`, `false` for `Server<false>`.
    bool resolveSsl(bool builtWithTls, std::string& reasonIfDisabled) const;
};

} // namespace lumina::config
