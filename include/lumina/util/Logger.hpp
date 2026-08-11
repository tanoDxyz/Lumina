#pragma once

#include <format>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

namespace lumina::util {

/// Severity levels, ordered low to high. A message is emitted only if its
/// level is >= the logger's current level (see Logger::setLevel).
enum class LogLevel { Trace = 0, Debug = 1, Info = 2, Warn = 3, Error = 4 };

/// Parses a log-level string ("trace"|"debug"|"info"|"warn"|"error") into
/// a LogLevel. Unrecognized input falls back to Info instead of throwing --
/// a typo shouldn't stop the server from starting.
///
/// @param name  Case-sensitive level name.
/// @return The matching LogLevel, or Info if unrecognized.
LogLevel logLevelFromString(std::string_view name);

/// Minimal thread-safe logger: writes timestamped lines to stdout. A
/// swap-in point for something like spdlog later -- every call routes
/// through log(level, message).
///
/// Usage: `Logger::instance().info("connection {} opened", id);`
class Logger {
public:
    /// Returns the process-wide logger instance (constructed on first use).
    static Logger& instance();

    /// Sets the minimum severity emitted. Typically called once at
    /// startup from ServerConfig::logLevel.
    void setLevel(LogLevel level);

    /// Writes one line if `level` is at or above the current threshold.
    /// Format: `[HH:MM:SS.mmm] [LEVEL] message`. Thread-safe; a mutex
    /// keeps concurrent log lines from interleaving.
    void log(LogLevel level, std::string_view message);

    /// @name Leveled convenience wrappers
    /// Each formats `fmt`/`args` with std::format and forwards to log().
    /// The format string is checked at compile time, so a mismatched `{}`
    /// is a build error, not runtime.
    /// ///@{
    template <typename... Args>
    void trace(std::format_string<Args...> fmt, Args&&... args) { logf(LogLevel::Trace, fmt, std::forward<Args>(args)...); }
    template <typename... Args>
    void debug(std::format_string<Args...> fmt, Args&&... args) { logf(LogLevel::Debug, fmt, std::forward<Args>(args)...); }
    template <typename... Args>
    void info(std::format_string<Args...> fmt, Args&&... args) { logf(LogLevel::Info, fmt, std::forward<Args>(args)...); }
    template <typename... Args>
    void warn(std::format_string<Args...> fmt, Args&&... args) { logf(LogLevel::Warn, fmt, std::forward<Args>(args)...); }
    template <typename... Args>
    void error(std::format_string<Args...> fmt, Args&&... args) { logf(LogLevel::Error, fmt, std::forward<Args>(args)...); }
    /// @}

private:
    Logger() = default;

    /// Shared by the leveled wrappers: skips formatting entirely (not
    /// just emission) when `level` is below threshold, so a disabled
    /// trace()/debug() costs one comparison, not a std::format call.
    template <typename... Args>
    void logf(LogLevel level, std::format_string<Args...> fmt, Args&&... args) {
        if (static_cast<int>(level) < static_cast<int>(level_)) return;
        log(level, std::format(fmt, std::forward<Args>(args)...));
    }

    std::mutex mutex_;
    LogLevel level_ = LogLevel::Info;
};

} // namespace lumina::util
