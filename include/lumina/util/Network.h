//
// Created by syed tanveer hussain on 06/08/2026.
//

#ifndef PROJECT_NETWORK_H
#define PROJECT_NETWORK_H
#include <string>
#include <vector>

namespace lumina::util {
    // Enumerates this machine's own IPv4 addresses on real network
    // interfaces (Wi-Fi, Ethernet, ...), excluding loopback (127.0.0.1).
    // Used purely for a friendlier startup log line -- when the server
    // binds to 0.0.0.0 ("all interfaces"), that address isn't something
    // anyone can actually type into a browser, so Server::onListen prints
    // these alongside 127.0.0.1 as the addresses other devices on the same
    // network can reach it at.
    //
    // Implemented via Asio's resolver (resolving this machine's own
    // hostname) rather than a POSIX-specific API like getifaddrs(), so it
    // stays portable without adding a second networking dependency --
    // Asio is already linked in for Core's future async work.
    //
    // Best-effort: returns an empty vector rather than throwing if
    // hostname resolution fails for any reason (e.g. no network
    // configured). Never fatal to the server's own ability to listen.
    std::vector<std::string> localIPv4Addresses();
} // util
// lumina

#endif //PROJECT_NETWORK_H
