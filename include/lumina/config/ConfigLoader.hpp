#pragma once

#include "lumina/config/ServerConfig.hpp"

namespace lumina::config {

/// Assembles a ServerConfig from three layers, lowest precedence first:
/// built-in defaults (see the field initializers in ServerConfig) -> the
/// JSON config file -> CLI flags. Stateless; every member is static.
class ConfigLoader {
public:
    /// Builds a fully-resolved, validated ServerConfig from the process's
    /// command-line arguments.
    ///
    /// The config file path defaults to "config/lumina.config.json"
    /// (relative to the working directory) and is silently skipped if that
    /// default doesn't exist -- running with zero arguments is meant to
    /// just work. Passing `--config=<path>` makes the file mandatory
    /// instead: a missing or invalid file at an explicit path throws.
    ///
    /// Recognized flags: `--config`, `--host`, `--port`, `--ssl`/`--no-ssl`,
    /// `--cert`, `--key`, `--passphrase`, `--tick-ms`, `--log-level`,
    /// `--static-root`, `--help`/`-h`. See printUsage() for the full text.
    ///
    /// @param argc  Argument count, as passed to main().
    /// @param argv  Argument vector, as passed to main(). argv[0] (the
    ///        executable path) is ignored.
    /// @return A ServerConfig that has already passed ServerConfig::validate().
    /// @throws std::invalid_argument on an unrecognized flag, a malformed
    ///         value (e.g. an out-of-range port), a missing explicit
    ///         `--config` file, invalid JSON in the config file, or any
    ///         failure from ServerConfig::validate().
    /// @note `--help`/`-h` prints usage and calls `std::exit(0)` directly --
    ///       it does not return.
    static ServerConfig load(int argc, char** argv);

    /// Prints the flag reference described above to stdout. Called
    /// internally by load() on `--help`; exposed publicly so main() (or
    /// tests) can invoke it directly without going through argument parsing.
    static void printUsage();
};

} // namespace lumina::config
