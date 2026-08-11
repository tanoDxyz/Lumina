//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/core/EventRouter.h"

#include "lumina/util/Logger.hpp"

#include <exception>

namespace lumina::core {
    std::size_t EventRouter::KeyHash::operator()(const Key& key) const noexcept {
        // Hash-combine: mixes the two string hashes rather than XOR-ing
        // them, so e.g. ("a","b") and ("b","a") don't collide.
        const std::size_t h1 = std::hash<std::string>{}(key.targetId);
        const std::size_t h2 = std::hash<std::string>{}(key.eventName);
        return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }

    void EventRouter::on(std::string targetId, std::string eventName, Handler handler) {
        handlers[Key{std::move(targetId), std::move(eventName)}] = std::move(handler);
    }

    bool EventRouter::dispatch(const std::string& targetId, const std::string& eventName,
                                const std::string& value) const {
        const auto it = handlers.find(Key{targetId, eventName});
        if (it == handlers.end()) {
            return false;
        }
        // Copied out, not invoked via the iterator: the handler typically
        // mutates a State<T>, whose subscribers often re-render and
        // re-register a fresh handler for this same (targetId, eventName)
        // before this call returns -- which would reassign `handlers[key]`
        // (the very std::function currently executing) out from under
        // `it->second`. A local copy lets the in-flight call finish
        // safely; the new registration takes over for the next dispatch().
        const Handler handler = it->second;
        try {
            handler(value);
        } catch (const std::exception& error) {
            // Must never propagate: this runs from Server::onMessage, a
            // uWS callback, and uWS can't tolerate an escaping exception
            // -- one bad handler (e.g. std::stof on malformed client
            // input) would otherwise crash the process for every open
            // connection, not just the one that triggered it.
            util::Logger::instance().error(
                "event handler for ({}, {}) threw: {}", targetId, eventName, error.what());
        } catch (...) {
            util::Logger::instance().error(
                "event handler for ({}, {}) threw a non-std::exception", targetId, eventName);
        }
        return true;
    }
} // core
// lumina
