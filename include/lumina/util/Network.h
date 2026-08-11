//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_NETWORK_H
#define PROJECT_NETWORK_H
#include <string>
#include <vector>

namespace lumina::util {
    // Enumerates this machine's own IPv4 addresses on real interfaces
    // (Wi-Fi, Ethernet, ...), excluding loopback. Used for a friendlier
    // startup log line: when bound to 0.0.0.0, Server::onListen prints
    // these as addresses other devices on the network can reach.
    //
    // Uses Asio's resolver (resolving our own hostname) instead of a
    // POSIX API like getifaddrs(), since Asio is already linked in.
    //
    // Best-effort: returns an empty vector instead of throwing if
    // resolution fails. Never fatal to the server starting.
    std::vector<std::string> localIPv4Addresses();
} // util
// lumina

#endif //PROJECT_NETWORK_H
