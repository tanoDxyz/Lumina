//
// Created by syed tanveer hussain on 06/08/2026.
//

#include "lumina/core/EventRouter.h"

namespace lumina::core {
    std::size_t EventRouter::KeyHash::operator()(const Key& key) const noexcept {
        // Standard hash-combine: mixes the two independent string hashes
        // rather than just XOR-ing them, so e.g. ("a","b") and ("b","a")
        // don't collide.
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
        it->second(value);
        return true;
    }
} // core
// lumina
