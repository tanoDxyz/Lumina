#include "lumina/net/IpFilter.hpp"

#include <catch2/catch_test_macros.hpp>

// IpFilter.hpp has no uWS/networking dependency at all -- pure string
// comparison logic -- so it's safe to unit test directly here, unlike the
// actual upgrade-handler rejection it drives (Server.hpp's own custom
// `upgrade` handler), which only gets exercised by a real handshake. That
// part is verified live in the browser instead, the same reason
// PerSocketData's own userAgent/remoteAddress capture was.

using lumina::net::addressMatchesRule;
using lumina::net::isAddressAllowed;
using lumina::net::isValidRule;
using lumina::net::normalizeAddress;

TEST_CASE("normalizeAddress: a plain address passes through unchanged", "[net][ipfilter]") {
    CHECK(normalizeAddress("127.0.0.1") == "127.0.0.1");
    CHECK(normalizeAddress("::1") == "::1");
    CHECK(normalizeAddress("10.0.0.5") == "10.0.0.5");
}

TEST_CASE("normalizeAddress: strips an IPv4-mapped-IPv6 prefix", "[net][ipfilter]") {
    CHECK(normalizeAddress("::ffff:127.0.0.1") == "127.0.0.1");
    CHECK(normalizeAddress("::ffff:10.0.0.5") == "10.0.0.5");
}

TEST_CASE("addressMatchesRule: an exact match succeeds", "[net][ipfilter]") {
    CHECK(addressMatchesRule("127.0.0.1", "127.0.0.1"));
    CHECK(addressMatchesRule("10.0.0.5", "10.0.0.5"));
}

TEST_CASE("addressMatchesRule: a mismatch fails", "[net][ipfilter]") {
    CHECK_FALSE(addressMatchesRule("127.0.0.1", "127.0.0.2"));
    CHECK_FALSE(addressMatchesRule("10.0.0.5", "10.0.0.50")); // no partial/prefix matching
}

TEST_CASE("addressMatchesRule: matches regardless of which side carries the "
          "IPv4-mapped-IPv6 prefix",
          "[net][ipfilter]") {
    // The real-world case this exists for: an operator writes a rule as
    // plain "127.0.0.1", but this particular connection happens to have
    // arrived reporting the IPv4-mapped-IPv6 form.
    CHECK(addressMatchesRule("::ffff:127.0.0.1", "127.0.0.1"));
    CHECK(addressMatchesRule("127.0.0.1", "::ffff:127.0.0.1"));
    CHECK(addressMatchesRule("::ffff:127.0.0.1", "::ffff:127.0.0.1"));
}

TEST_CASE("isAddressAllowed: an empty rules list is unrestricted -- everything matches",
          "[net][ipfilter]") {
    CHECK(isAddressAllowed("127.0.0.1", {}));
    CHECK(isAddressAllowed("203.0.113.7", {}));
}

TEST_CASE("isAddressAllowed: an address matching any one rule in the list is allowed",
          "[net][ipfilter]") {
    const std::vector<std::string> rules = {"127.0.0.1", "10.0.0.5", "192.168.1.1"};
    CHECK(isAddressAllowed("127.0.0.1", rules));
    CHECK(isAddressAllowed("10.0.0.5", rules));
    CHECK(isAddressAllowed("192.168.1.1", rules));
}

TEST_CASE("isAddressAllowed: an address matching none of a non-empty rules list is rejected",
          "[net][ipfilter]") {
    const std::vector<std::string> rules = {"127.0.0.1", "10.0.0.5"};
    CHECK_FALSE(isAddressAllowed("203.0.113.7", rules));
    CHECK_FALSE(isAddressAllowed("10.0.0.6", rules)); // close, but not an exact match
}

TEST_CASE("isAddressAllowed: a single-entry allowlist still uses exact matching, not "
          "'anything goes once configured'",
          "[net][ipfilter]") {
    CHECK(isAddressAllowed("127.0.0.1", {"127.0.0.1"}));
    CHECK_FALSE(isAddressAllowed("127.0.0.2", {"127.0.0.1"}));
}

// --- CIDR range matching ----------------------------------------------------
TEST_CASE("addressMatchesRule: a /24 CIDR range matches every address in that subnet",
          "[net][ipfilter]") {
    CHECK(addressMatchesRule("10.0.0.1", "10.0.0.0/24"));
    CHECK(addressMatchesRule("10.0.0.254", "10.0.0.0/24"));
    CHECK(addressMatchesRule("10.0.0.0", "10.0.0.0/24"));   // the network address itself
    CHECK(addressMatchesRule("10.0.0.255", "10.0.0.0/24")); // the broadcast address
}

TEST_CASE("addressMatchesRule: a /24 CIDR range does not match an address outside that subnet",
          "[net][ipfilter]") {
    CHECK_FALSE(addressMatchesRule("10.0.1.1", "10.0.0.0/24"));
    CHECK_FALSE(addressMatchesRule("10.1.0.1", "10.0.0.0/24"));
    CHECK_FALSE(addressMatchesRule("11.0.0.1", "10.0.0.0/24"));
}

TEST_CASE("addressMatchesRule: /32 behaves as an exact match; /0 matches every IPv4 address",
          "[net][ipfilter]") {
    CHECK(addressMatchesRule("10.0.0.5", "10.0.0.5/32"));
    CHECK_FALSE(addressMatchesRule("10.0.0.6", "10.0.0.5/32"));

    CHECK(addressMatchesRule("1.2.3.4", "0.0.0.0/0"));
    CHECK(addressMatchesRule("255.255.255.255", "0.0.0.0/0"));
}

TEST_CASE("addressMatchesRule: a rule written with stray host bits set still behaves as the "
          "range its own prefix length describes",
          "[net][ipfilter]") {
    // "10.0.0.5/24" describes the same range as "10.0.0.0/24" -- the
    // network address is masked down to its own range's base before
    // comparing, matching how real CIDR implementations treat this
    // rather than rejecting it as malformed (only genuinely invalid
    // syntax is rejected, see isValidRule()'s own tests below).
    CHECK(addressMatchesRule("10.0.0.200", "10.0.0.5/24"));
    CHECK_FALSE(addressMatchesRule("10.0.1.1", "10.0.0.5/24"));
}

TEST_CASE("addressMatchesRule: a non-IPv4 address never matches a CIDR rule", "[net][ipfilter]") {
    // No IPv6-range logic to fall back to -- see addressMatchesRule()'s
    // own doc comment.
    CHECK_FALSE(addressMatchesRule("::1", "10.0.0.0/24"));
}

TEST_CASE("addressMatchesRule: an address never matches a malformed CIDR-shaped rule",
          "[net][ipfilter]") {
    // Fails closed, not open -- a typo'd rule should never accidentally
    // become "matches everything."
    CHECK_FALSE(addressMatchesRule("10.0.0.1", "10.0.0.0/33"));
    CHECK_FALSE(addressMatchesRule("10.0.0.1", "10.0.0/24"));
    CHECK_FALSE(addressMatchesRule("10.0.0.1", "10.0.0.0/"));
}

TEST_CASE("isAddressAllowed: an allowlist mixing exact IPs and CIDR ranges checks both kinds",
          "[net][ipfilter]") {
    const std::vector<std::string> rules = {"127.0.0.1", "10.0.0.0/24"};
    CHECK(isAddressAllowed("127.0.0.1", rules));  // exact match
    CHECK(isAddressAllowed("10.0.0.42", rules));  // CIDR match
    CHECK_FALSE(isAddressAllowed("10.0.1.42", rules));
}

// --- isValidRule() ----------------------------------------------------------
TEST_CASE("isValidRule: any rule with no '/' is always valid", "[net][ipfilter]") {
    CHECK(isValidRule("127.0.0.1"));
    CHECK(isValidRule("::1"));
    CHECK(isValidRule("not-even-an-ip")); // plain exact-match rules are deliberately untyped
}

TEST_CASE("isValidRule: a well-formed CIDR range is valid", "[net][ipfilter]") {
    CHECK(isValidRule("10.0.0.0/24"));
    CHECK(isValidRule("0.0.0.0/0"));
    CHECK(isValidRule("255.255.255.255/32"));
}

TEST_CASE("isValidRule: a CIDR-shaped rule with an out-of-range prefix length is invalid",
          "[net][ipfilter]") {
    CHECK_FALSE(isValidRule("10.0.0.0/33"));
    CHECK_FALSE(isValidRule("10.0.0.0/-1"));
}

TEST_CASE("isValidRule: a CIDR-shaped rule with a malformed network address is invalid",
          "[net][ipfilter]") {
    CHECK_FALSE(isValidRule("10.0.0/24"));      // only 3 octets
    CHECK_FALSE(isValidRule("10.0.0.0.0/24"));  // 5 octets
    CHECK_FALSE(isValidRule("10.0.0.256/24"));  // out-of-range octet
    CHECK_FALSE(isValidRule("10.0.0.0/"));      // missing prefix length
    CHECK_FALSE(isValidRule("10.0.0.0/abc"));   // non-numeric prefix length
}
