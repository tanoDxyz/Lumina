#pragma once

#include "lumina/config/ServerConfig.hpp"

namespace lumina::config {

/// Builds a ServerConfig from three layers, lowest precedence first:
/// built-in defaults -> JSON config file -> CLI flags. Stateless.
class ConfigLoader {
public:
    /// Builds a fully-resolved, validated ServerConfig from command-line
    /// arguments.
    ///
    /// Config file defaults to "config/lumina.config.json" and is skipped
    /// silently if missing. `--config=<path>` makes the file mandatory --
    /// a missing or invalid file at an explicit path throws.
    ///
    /// Recognized flags: `--config`, `--host`, `--port`, `--ssl`/`--no-ssl`,
    /// `--cert`, `--key`, `--passphrase`, `--tick-ms`, `--log-level`,
    /// `--static-root`, `--max-upload-bytes`, `--allowed-remote-addresses`,
    /// `--help`/`-h`. See printUsage() for full text.
    ///
    /// @param argc  Argument count, as passed to main().
    /// @param argv  Argument vector, as passed to main(). argv[0] is ignored.
    /// @return A validated ServerConfig.
    /// @throws std::invalid_argument on an unrecognized flag, a malformed
    ///         value, a missing explicit `--config` file, invalid JSON, or
    ///         a validate() failure.
    /// @note `--help`/`-h` prints usage and calls `std::exit(0)` -- does not return.
    static ServerConfig load(int argc, char** argv);

    /// Prints the flag reference to stdout. Called by load() on `--help`;
    /// public so main()/tests can call it directly.
    static void printUsage();
};

} // namespace lumina::config
