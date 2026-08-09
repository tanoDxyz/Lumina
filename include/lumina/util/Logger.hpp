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

/// Parses a config/CLI log-level string ("trace"|"debug"|"info"|"warn"|
/// "error") into a LogLevel. Unrecognized input falls back to
/// LogLevel::Info rather than throwing -- a typo in a log-level flag
/// shouldn't prevent the server from starting.
///
/// @param name  Case-sensitive level name, e.g. from ServerConfig::logLevel.
/// @return The matching LogLevel, or LogLevel::Info if `name` isn't recognized.
LogLevel logLevelFromString(std::string_view name);

/// Minimal dependency-free leveled logger: thread-safe, writes timestamped
/// lines to stdout. This is a deliberate swap-in point for something like
/// spdlog later -- every call site routes through log(level, message), so
/// only this class needs to change.
///
/// Usage: `Logger::instance().info("connection {} opened", id);`
class Logger {
public:
    /// Returns the process-wide logger instance (function-local static,
    /// constructed on first use, thread-safe per C++11 initialization rules).
    static Logger& instance();

    /// Sets the minimum severity that will actually be emitted. Typically
    /// called once at startup from ServerConfig::logLevel via
    /// logLevelFromString(). Thread-safe with respect to concurrent log
    /// calls, though in practice this is only ever called before the
    /// server starts accepting connections.
    void setLevel(LogLevel level);

    /// Writes one line if `level` is at or above the current threshold.
    /// Format: `[HH:MM:SS.mmm] [LEVEL] message`. Safe to call from any
    /// thread; internally serialized by a mutex so concurrent log lines
    /// from different threads (e.g. the event-loop thread and
    /// TickBroadcaster's thread) don't interleave mid-line.
    void log(LogLevel level, std::string_view message);

    /// @name Leveled convenience wrappers
    /// Each formats `fmt`/`args` with std::format and forwards to log().
    /// The format string is checked at compile time (std::format_string),
    /// so a mismatched `{}` placeholder is a build error, not a runtime one.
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

    /// Shared implementation behind the leveled wrappers above: skips
    /// formatting entirely (not just emission) when `level` is below the
    /// current threshold, so a disabled trace()/debug() call costs one
    /// integer comparison, not a std::format call.
    template <typename... Args>
    void logf(LogLevel level, std::format_string<Args...> fmt, Args&&... args) {
        if (static_cast<int>(level) < static_cast<int>(level_)) return;
        log(level, std::format(fmt, std::forward<Args>(args)...));
    }

    std::mutex mutex_;
    LogLevel level_ = LogLevel::Info;
};

} // namespace lumina::util
