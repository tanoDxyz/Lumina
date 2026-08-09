//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/util/Network.h"

#include <asio.hpp>

#include <algorithm>
#include <chrono>
#include <future>
#include <thread>

namespace lumina::util {
    namespace {
        std::vector<std::string> resolveLocalIPv4Addresses() {
            std::vector<std::string> addresses;
            try {
                asio::io_context io;
                asio::ip::tcp::resolver resolver(io);
                // Resolving our own hostname with no service name returns
                // one endpoint per IP address configured on this machine --
                // exactly the set another device on the same network could
                // use to reach us.
                const auto results = resolver.resolve(asio::ip::host_name(), "");

                for (const auto& entry : results) {
                    const auto address = entry.endpoint().address();
                    if (address.is_v4() && !address.is_loopback()) {
                        addresses.push_back(address.to_string());
                    }
                }

                // Resolver order isn't guaranteed stable across platforms;
                // sorting just keeps the log output deterministic run to run.
                std::sort(addresses.begin(), addresses.end());
                addresses.erase(std::unique(addresses.begin(), addresses.end()), addresses.end());
            } catch (const std::exception&) {
                // Best-effort: no network, no resolvable hostname, etc. all
                // just mean "nothing to report", not a reason to fail startup.
            }
            return addresses;
        }
    } // namespace

    std::vector<std::string> localIPv4Addresses() {
        // Hostname resolution goes through the OS resolver, which in rare
        // environments (no network configured, a broken DNS/mDNS setup) can
        // hang far longer than a startup log line is worth waiting for --
        // this has been observed to stall unpredictably even when a direct
        // standalone call resolves in milliseconds. Run it on its own
        // thread with a hard deadline so a slow/hung resolver can never
        // delay the server actually starting to accept connections; on
        // timeout, detach the worker and report no addresses rather than
        // block.
        std::promise<std::vector<std::string>> promise;
        std::future<std::vector<std::string>> future = promise.get_future();

        std::thread worker([promise = std::move(promise)]() mutable {
            promise.set_value(resolveLocalIPv4Addresses());
        });

        constexpr std::chrono::milliseconds kResolveTimeout{500};
        if (future.wait_for(kResolveTimeout) == std::future_status::ready) {
            worker.join();
            return future.get();
        }

        worker.detach();
        return {};
    }
} // util
// lumina
