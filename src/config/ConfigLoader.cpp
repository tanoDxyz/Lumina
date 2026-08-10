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

std::uint16_t parsePort(std::string_view text) {
    int value = std::stoi(std::string(text));
    if (value < 1 || value > 65535) {
        throw std::invalid_argument("port must be between 1 and 65535, got " + std::string(text));
    }
    return static_cast<std::uint16_t>(value);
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

    if (json.contains("host")) config.host = json.at("host").get<std::string>();
    if (json.contains("port")) config.port = json.at("port").get<std::uint16_t>();
    if (json.contains("logLevel")) config.logLevel = json.at("logLevel").get<std::string>();
    if (json.contains("staticRoot")) config.staticRoot = json.at("staticRoot").get<std::string>();
    if (json.contains("tickIntervalMs")) {
        config.tickInterval = std::chrono::milliseconds(json.at("tickIntervalMs").get<std::int64_t>());
    }
    if (json.contains("maxUploadBytes")) {
        config.maxUploadBytes = json.at("maxUploadBytes").get<std::uint64_t>();
    }
    if (json.contains("ssl")) {
        const auto& ssl = json.at("ssl");
        if (ssl.contains("enabled")) config.ssl.enabled = ssl.at("enabled").get<bool>();
        if (ssl.contains("certFile")) config.ssl.certFile = ssl.at("certFile").get<std::string>();
        if (ssl.contains("keyFile")) config.ssl.keyFile = ssl.at("keyFile").get<std::string>();
        if (ssl.contains("passphrase")) config.ssl.passphrase = ssl.at("passphrase").get<std::string>();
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
            config.tickInterval = std::chrono::milliseconds(std::stoll(std::string(valueOf(arg))));
        } else if (isFlag(arg, "--log-level")) {
            config.logLevel = std::string(valueOf(arg));
        } else if (isFlag(arg, "--static-root")) {
            config.staticRoot = std::string(valueOf(arg));
        } else if (isFlag(arg, "--max-upload-bytes")) {
            config.maxUploadBytes = std::stoull(std::string(valueOf(arg)));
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
        "  --help              Show this message\n";
}

} // namespace lumina::config
