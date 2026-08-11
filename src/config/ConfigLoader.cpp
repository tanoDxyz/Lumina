#include "lumina/config/ConfigLoader.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace lumina::config {

namespace {

constexpr std::string_view kDefaultConfigPath = "config/lumina.config.json";

std::string_view valueOf(std::string_view arg) {
    auto pos = arg.find('=');
    return pos == std::string_view::npos ? std::string_view{} : arg.substr(pos + 1);
}

bool isFlag(std::string_view arg, std::string_view name) {
    if (arg == name) return true;
    return arg.size() > name.size() && arg.starts_with(name) && arg[name.size()] == '=';
}

// Splits a comma-separated CLI value, dropping empty entries -- so a
// stray trailing comma ("a,b,") doesn't produce a bogus empty rule
// (isAddressAllowed() treats an empty *vector* as unrestricted, not an
// empty *entry* as match-nothing).
std::vector<std::string> splitCommaList(std::string_view text) {
    std::vector<std::string> result;
    std::size_t start = 0;
    while (start <= text.size()) {
        const auto comma = text.find(',', start);
        const auto end = comma == std::string_view::npos ? text.size() : comma;
        if (end > start) result.emplace_back(text.substr(start, end - start));
        if (comma == std::string_view::npos) break;
        start = comma + 1;
    }
    return result;
}

// Parses `text` as an integer for `flagName`; error message names the
// flag instead of repeating std::stoll's unhelpful default text.
long long parseIntFlag(std::string_view flagName, std::string_view text) {
    try {
        return std::stoll(std::string(text));
    } catch (const std::exception&) {
        throw std::invalid_argument(
            std::string(flagName) + " expects an integer, got '" + std::string(text) + "'");
    }
}

// Shared by the CLI and JSON paths: rejects a port outside 1-65535
// instead of silently wrapping (e.g. -1 -> 65535 via a plain cast).
std::uint16_t validatePortRange(long long value) {
    if (value < 1 || value > 65535) {
        throw std::invalid_argument("port must be between 1 and 65535, got " + std::to_string(value));
    }
    return static_cast<std::uint16_t>(value);
}

std::uint16_t parsePort(std::string_view text) {
    return validatePortRange(parseIntFlag("--port", text));
}

// Same idea as validatePortRange(): rejects a negative value instead of
// letting it wrap to a huge unsigned number, defeating the upload cap.
std::uint64_t validateUploadBytesRange(long long value) {
    if (value <= 0) {
        throw std::invalid_argument("maxUploadBytes must be positive, got " + std::to_string(value));
    }
    return static_cast<std::uint64_t>(value);
}

void mergeFromFile(ServerConfig& config, const std::string& path) {
    std::ifstream stream(path);
    if (!stream.is_open()) {
        throw std::invalid_argument("config file not found: " + path);
    }

    nlohmann::json json;
    try {
        stream >> json;
    } catch (const nlohmann::json::parse_error& error) {
        throw std::invalid_argument("config file '" + path + "' is not valid JSON: " + error.what());
    }

    // One try/catch around all fields: a wrong JSON type throws
    // nlohmann::json::type_error, caught below and rewrapped with the
    // config path so the error says what file/field is at fault.
    // `port`/`maxUploadBytes` read as `long long` first and go through
    // validatePortRange()/validateUploadBytesRange(), since nlohmann's
    // direct uint conversion is an unchecked static_cast.
    try {
        if (json.contains("host")) config.host = json.at("host").get<std::string>();
        if (json.contains("port")) config.port = validatePortRange(json.at("port").get<long long>());
        if (json.contains("logLevel")) config.logLevel = json.at("logLevel").get<std::string>();
        if (json.contains("staticRoot")) config.staticRoot = json.at("staticRoot").get<std::string>();
        if (json.contains("tickIntervalMs")) {
            config.tickInterval = std::chrono::milliseconds(json.at("tickIntervalMs").get<std::int64_t>());
        }
        if (json.contains("maxUploadBytes")) {
            config.maxUploadBytes = validateUploadBytesRange(json.at("maxUploadBytes").get<long long>());
        }
        if (json.contains("allowedRemoteAddresses")) {
            config.allowedRemoteAddresses = json.at("allowedRemoteAddresses").get<std::vector<std::string>>();
        }
        if (json.contains("ssl")) {
            const auto& ssl = json.at("ssl");
            if (ssl.contains("enabled")) config.ssl.enabled = ssl.at("enabled").get<bool>();
            if (ssl.contains("certFile")) config.ssl.certFile = ssl.at("certFile").get<std::string>();
            if (ssl.contains("keyFile")) config.ssl.keyFile = ssl.at("keyFile").get<std::string>();
            if (ssl.contains("passphrase")) config.ssl.passphrase = ssl.at("passphrase").get<std::string>();
        }
    } catch (const nlohmann::json::exception& error) {
        throw std::invalid_argument("config file '" + path + "' has an invalid field: " + error.what());
    }
}

void mergeFromArgs(ServerConfig& config, int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            ConfigLoader::printUsage();
            std::exit(0);
        } else if (isFlag(arg, "--config")) {
            continue; // consumed in a separate pass before the config file loads
        } else if (isFlag(arg, "--host")) {
            config.host = std::string(valueOf(arg));
        } else if (isFlag(arg, "--port")) {
            config.port = parsePort(valueOf(arg));
        } else if (arg == "--ssl") {
            config.ssl.enabled = true;
        } else if (arg == "--no-ssl") {
            config.ssl.enabled = false;
        } else if (isFlag(arg, "--cert")) {
            config.ssl.certFile = std::string(valueOf(arg));
        } else if (isFlag(arg, "--key")) {
            config.ssl.keyFile = std::string(valueOf(arg));
        } else if (isFlag(arg, "--passphrase")) {
            config.ssl.passphrase = std::string(valueOf(arg));
        } else if (isFlag(arg, "--tick-ms")) {
            config.tickInterval = std::chrono::milliseconds(parseIntFlag("--tick-ms", valueOf(arg)));
        } else if (isFlag(arg, "--log-level")) {
            config.logLevel = std::string(valueOf(arg));
        } else if (isFlag(arg, "--static-root")) {
            config.staticRoot = std::string(valueOf(arg));
        } else if (isFlag(arg, "--max-upload-bytes")) {
            config.maxUploadBytes = validateUploadBytesRange(parseIntFlag("--max-upload-bytes", valueOf(arg)));
        } else if (isFlag(arg, "--allowed-remote-addresses")) {
            config.allowedRemoteAddresses = splitCommaList(valueOf(arg));
        } else {
            throw std::invalid_argument("unrecognized argument: " + std::string(arg));
        }
    }
}

} // namespace

ServerConfig ConfigLoader::load(int argc, char** argv) {
    ServerConfig config;

    std::string configPath(kDefaultConfigPath);
    bool explicitConfig = false;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (isFlag(arg, "--config")) {
            configPath = std::string(valueOf(arg));
            explicitConfig = true;
        }
    }

    if (explicitConfig || std::filesystem::exists(configPath)) {
        mergeFromFile(config, configPath);
    }

    mergeFromArgs(config, argc, argv);
    config.validate();
    return config;
}

void ConfigLoader::printUsage() {
    std::cout <<
        "Lumina Phase 0 server\n\n"
        "Usage: lumina [options]\n\n"
        "  --config=PATH       Load settings from a JSON file\n"
        "                      (default: config/lumina.config.json if present)\n"
        "  --host=HOST         Bind address (default: 0.0.0.0)\n"
        "  --port=PORT         Bind port (default: 8080)\n"
        "  --ssl / --no-ssl    Enable/disable TLS (default: disabled)\n"
        "  --cert=PATH         TLS certificate file (required if --ssl)\n"
        "  --key=PATH          TLS private key file (required if --ssl)\n"
        "  --passphrase=TEXT   TLS private key passphrase (optional)\n"
        "  --tick-ms=N         Broadcast tick interval in milliseconds (default: 1000)\n"
        "  --log-level=LEVEL   trace|debug|info|warn|error (default: info)\n"
        "  --static-root=PATH  Directory containing index.html (default: www)\n"
        "  --max-upload-bytes=N  Hard cap on one upload's body size, in bytes\n"
        "                      (default: 20971520, i.e. 20 MiB)\n"
        "  --allowed-remote-addresses=IP,IP,...  Only these remote addresses may\n"
        "                      connect (default: unrestricted); entries may be\n"
        "                      exact IPs (\"127.0.0.1\") or IPv4 CIDR ranges\n"
        "                      (\"10.0.0.0/24\"); see Server::onConnectionAttempt()\n"
        "                      for custom logic\n"
        "  --help              Show this message\n";
}

} // namespace lumina::config
