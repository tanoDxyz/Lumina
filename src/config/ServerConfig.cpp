#include "lumina/config/ServerConfig.hpp"

#include <filesystem>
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
    if (!std::filesystem::exists(ssl.certFile)) {
        reasonIfDisabled = "certFile not found: " + ssl.certFile;
        return false;
    }
    if (!std::filesystem::exists(ssl.keyFile)) {
        reasonIfDisabled = "keyFile not found: " + ssl.keyFile;
        return false;
    }
    return true;
}

} // namespace lumina::config
