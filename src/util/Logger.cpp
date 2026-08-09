#include "lumina/util/Logger.hpp"

#include <array>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>

namespace lumina::util {

LogLevel logLevelFromString(std::string_view name) {
    if (name == "trace") return LogLevel::Trace;
    if (name == "debug") return LogLevel::Debug;
    if (name == "info") return LogLevel::Info;
    if (name == "warn") return LogLevel::Warn;
    if (name == "error") return LogLevel::Error;
    return LogLevel::Info;
}

namespace {

constexpr std::array<const char*, 5> kLevelNames{"TRACE", "DEBUG", "INFO ", "WARN ", "ERROR"};

// Hand-rolled instead of std::format's chrono specifiers, whose library
// support is still inconsistent across toolchains -- not worth gating
// basic logging on.
std::string timestamp() {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t t = system_clock::to_time_t(now);
    std::tm tmBuf{};
    localtime_r(&t, &tmBuf);

    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d.%03d",
                  tmBuf.tm_hour, tmBuf.tm_min, tmBuf.tm_sec, static_cast<int>(ms.count()));
    return buf;
}

} // namespace

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

void Logger::setLevel(LogLevel level) {
    level_ = level;
}

void Logger::log(LogLevel level, std::string_view message) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::cout << "[" << timestamp() << "] [" << kLevelNames[static_cast<int>(level)] << "] "
              << message << "\n";
}

} // namespace lumina::util
