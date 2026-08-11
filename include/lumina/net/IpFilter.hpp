#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace lumina::net {

/// Strips the IPv4-mapped-IPv6 prefix ("::ffff:") off `address`, if
/// present -- e.g. "::ffff:127.0.0.1" becomes "127.0.0.1". "127.0.0.1" and
/// "::1" pass through unchanged.
///
/// Needed because uWS's getRemoteAddressAsText() can report either form
/// for the same connection depending on socket family/dual-stack config,
/// and an allowlist rule like "127.0.0.1" should match regardless.
std::string normalizeAddress(std::string_view address);

/// True if `address` matches `rule`, after normalizing both (see
/// normalizeAddress()). Two forms, auto-detected by whether `rule`
/// contains '/':
///
///  - No '/': exact string match ("127.0.0.1", "::1", ...).
///  - Contains '/': `rule` is an IPv4 CIDR range ("10.0.0.0/24");
///    `address` matches if it falls inside it. IPv6 CIDR ranges aren't
///    supported -- an invalid CIDR rule (see isValidRule()) or a
///    non-IPv4 `address` never matches.
bool addressMatchesRule(std::string_view address, std::string_view rule);

/// True if `rules` is empty (no restriction -- the default) or `address`
/// matches at least one entry (allowlist semantics: one match is enough).
bool isAddressAllowed(std::string_view address, const std::vector<std::string>& rules);

/// True if `rule` is well-formed enough to ever match anything. Meant for
/// ServerConfig::validate() to catch a typo'd rule at startup instead of
/// it silently matching nothing forever at connection time.
///
/// A `rule` without '/' is always valid (plain exact-match rules have no
/// structure to get wrong). A `rule` with '/' must be a syntactically
/// valid IPv4 CIDR expression -- dotted-quad plus a 0-32 prefix length;
/// anything else ("10.0.0.0/33", "10.0.0/24", "10.0.0.0/") is not.
bool isValidRule(std::string_view rule);

} // namespace lumina::net
