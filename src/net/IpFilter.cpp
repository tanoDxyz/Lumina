#include "lumina/net/IpFilter.hpp"

#include <cstdint>
#include <optional>

namespace lumina::net {

namespace {
    // Parses a dotted-quad IPv4 address ("a.b.c.d") into a 32-bit
    // host-order integer. Strict, not lenient -- rejects anything but
    // exactly four 0-255 decimal octets separated by three dots. A rule
    // silently matching more or fewer addresses than intended is worse
    // than being rejected outright by isValidRule().
    std::optional<std::uint32_t> parseIpv4(std::string_view text) {
        std::uint32_t result = 0;
        int octetCount = 0;
        std::size_t start = 0;
        while (start <= text.size()) {
            const auto dot = text.find('.', start);
            const auto end = dot == std::string_view::npos ? text.size() : dot;
            const std::string_view octetText = text.substr(start, end - start);
            if (octetText.empty() || octetText.size() > 3) return std::nullopt;
            int value = 0;
            for (const char c : octetText) {
                if (c < '0' || c > '9') return std::nullopt;
                value = value * 10 + (c - '0');
            }
            if (value > 255) return std::nullopt;
            result = (result << 8) | static_cast<std::uint32_t>(value);
            ++octetCount;
            if (dot == std::string_view::npos) break;
            start = dot + 1;
        }
        if (octetCount != 4) return std::nullopt;
        return result;
    }

    struct Cidr {
        std::uint32_t network; // host-order, already masked
        std::uint32_t mask;
    };

    // Parses "a.b.c.d/n" (0 <= n <= 32). The network address is masked
    // down to its range's base, so stray host bits ("10.0.0.5/24") still
    // behave as the range the prefix describes (10.0.0.0/24), matching
    // real-world CIDR behavior. Only syntax (dotted-quad plus a 0-32
    // prefix) is rejected here.
    std::optional<Cidr> parseCidr(std::string_view rule) {
        const auto slash = rule.find('/');
        if (slash == std::string_view::npos) return std::nullopt;

        const auto network = parseIpv4(rule.substr(0, slash));
        if (!network) return std::nullopt;

        const std::string_view prefixText = rule.substr(slash + 1);
        if (prefixText.empty() || prefixText.size() > 2) return std::nullopt;
        int prefixLen = 0;
        for (const char c : prefixText) {
            if (c < '0' || c > '9') return std::nullopt;
            prefixLen = prefixLen * 10 + (c - '0');
        }
        if (prefixLen > 32) return std::nullopt;

        const std::uint32_t mask = prefixLen == 0 ? 0u : (~std::uint32_t(0)) << (32 - prefixLen);
        return Cidr{*network & mask, mask};
    }
} // namespace

std::string normalizeAddress(std::string_view address) {
    constexpr std::string_view kIpv4MappedPrefix = "::ffff:";
    if (address.starts_with(kIpv4MappedPrefix)) {
        return std::string(address.substr(kIpv4MappedPrefix.size()));
    }
    return std::string(address);
}

bool addressMatchesRule(std::string_view address, std::string_view rule) {
    const std::string normalizedAddress = normalizeAddress(address);
    const std::string normalizedRule = normalizeAddress(rule);

    if (normalizedRule.find('/') != std::string::npos) {
        const auto cidr = parseCidr(normalizedRule);
        const auto addr = parseIpv4(normalizedAddress);
        if (!cidr || !addr) return false;
        return (*addr & cidr->mask) == cidr->network;
    }

    return normalizedAddress == normalizedRule;
}

bool isAddressAllowed(std::string_view address, const std::vector<std::string>& rules) {
    if (rules.empty()) return true;
    for (const auto& rule : rules) {
        if (addressMatchesRule(address, rule)) return true;
    }
    return false;
}

bool isValidRule(std::string_view rule) {
    if (rule.find('/') == std::string_view::npos) return true;
    return parseCidr(rule).has_value();
}

} // namespace lumina::net
