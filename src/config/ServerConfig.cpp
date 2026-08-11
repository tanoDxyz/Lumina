#include "lumina/config/ServerConfig.hpp"

#include "lumina/net/IpFilter.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace lumina::config {

void ServerConfig::validate() const {
    if (port == 0) {
        throw std::invalid_argument("port must be non-zero");
    }
    if (tickInterval.count() <= 0) {
        throw std::invalid_argument("tickIntervalMs must be positive");
    }
    if (logLevel != "trace" && logLevel != "debug" && logLevel != "info" &&
        logLevel != "warn" && logLevel != "error") {
        throw std::invalid_argument(
            "logLevel must be one of trace|debug|info|warn|error, got '" + logLevel + "'");
    }
    if (!std::filesystem::exists(staticRoot)) {
        throw std::invalid_argument("staticRoot directory does not exist: " + staticRoot);
    }
    if (maxUploadBytes == 0) {
        throw std::invalid_argument("maxUploadBytes must be positive");
    }
    for (const auto& rule : allowedRemoteAddresses) {
        if (!lumina::net::isValidRule(rule)) {
            throw std::invalid_argument(
                "allowedRemoteAddresses entry '" + rule +
                "' looks like a CIDR range but isn't a valid one (expected "
                "\"a.b.c.d/0\"-\"a.b.c.d/32\")");
        }
    }
}

bool ServerConfig::resolveSsl(bool builtWithTls, std::string& reasonIfDisabled) const {
    if (!ssl.enabled) {
        reasonIfDisabled = "ssl.enabled is false";
        return false;
    }
    if (!builtWithTls) {
        reasonIfDisabled =
            "this binary was built without TLS support "
            "(reinstall uwebsockets[ssl] and reconfigure with -DLUMINA_ENABLE_SSL=ON)";
        return false;
    }
    if (ssl.certFile.empty() || ssl.keyFile.empty()) {
        reasonIfDisabled = "ssl.certFile/keyFile not set";
        return false;
    }
    // Opening the file (not just exists()) catches a cert/key that
    // exists but isn't readable -- e.g. wrong permissions -- before it
    // fails later inside OpenSSL with a less obvious error.
    if (!std::ifstream(ssl.certFile).is_open()) {
        reasonIfDisabled = "certFile not found or not readable: " + ssl.certFile;
        return false;
    }
    if (!std::ifstream(ssl.keyFile).is_open()) {
        reasonIfDisabled = "keyFile not found or not readable: " + ssl.keyFile;
        return false;
    }
    return true;
}

} // namespace lumina::config
