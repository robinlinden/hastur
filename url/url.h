// SPDX-FileCopyrightText: 2022-2023 David Zero <zero-one@zer0-one.net>
// SPDX-FileCopyrightText: 2021-2026 Robin Lindén <dev@robinlinden.eu>
//
// SPDX-License-Identifier: BSD-2-Clause

#ifndef URL_URL_H_
#define URL_URL_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace url {

void icu_cleanup();

enum class HostType : std::uint8_t { DnsDomain, Ip4Addr, Ip6Addr, Opaque, Empty };

struct Host {
    HostType type;

    std::variant<std::string, std::uint32_t, std::array<std::uint16_t, 8>> data;

    [[nodiscard]] std::string serialize() const;

    bool operator==(Host const &) const = default;
};

struct Origin {
    std::string scheme;
    Host host;
    std::optional<std::uint16_t> port;
    std::optional<std::string> domain;
    // If opaque, then this Origin should serialize to (null). All opaque origins are equal to each other, and not equal
    // to all non-opaque origins.
    bool opaque = false;

    [[nodiscard]] std::string serialize() const;
    [[nodiscard]] std::variant<std::monostate, std::string, Host> effective_domain() const;

    // https://html.spec.whatwg.org/multipage/browsers.html#same-origin
    bool operator==(Origin const &b) const {
        if (opaque && b.opaque) {
            return true;
        }

        if (!opaque && !b.opaque && scheme == b.scheme && host == b.host && port == b.port) {
            return true;
        }

        return false;
    }

    // https://html.spec.whatwg.org/multipage/browsers.html#same-origin-domain
    [[nodiscard]] constexpr bool is_same_origin_domain(Origin const &b) const {
        if (opaque && b.opaque) {
            return true;
        }

        if (!opaque && !b.opaque) {
            if (scheme == b.scheme && domain == b.domain && domain.has_value() && b.domain.has_value()) {
                return true;
            }

            if (*this == b && domain == b.domain && !domain.has_value() && !b.domain.has_value()) {
                return true;
            }
        }

        return false;
    }
};

/**
 * Generates a new Blob URL for the given origin.
 */
std::string blob_url_create(Origin const &origin);

struct Url {
    std::string scheme;
    std::string user;
    std::string passwd;
    std::optional<Host> host;
    std::optional<std::uint16_t> port;
    std::variant<std::string, std::vector<std::string>> path;
    std::optional<std::string> query;
    std::optional<std::string> fragment;

    [[nodiscard]] std::string serialize(bool exclude_fragment = false, bool rfc3986_norm = false) const;
    [[nodiscard]] std::string serialize_path() const;

    [[nodiscard]] Origin origin() const;

    // Parses the query as application/x-www-form-urlencoded, preserving the
    // order of and any repeated keys in the query.
    [[nodiscard]] std::vector<std::pair<std::string, std::string>> query_pairs() const;

    [[nodiscard]] constexpr bool includes_credentials() const { return !user.empty() || !passwd.empty(); }
    [[nodiscard]] constexpr bool has_opaque_path() const { return std::holds_alternative<std::string>(path); }

    // https://url.spec.whatwg.org/#url-equivalence
    bool operator==(Url const &b) const { return serialize() == b.serialize(); }
};

inline std::string to_string(url::Url const &url) {
    return url.serialize();
}

enum class ValidationError : std::uint8_t {
    // IDNA
    DomainToAscii,
    DomainToUnicode,
    // Host parsing
    HostInvalidCodePoint,
    IPv4EmptyPart,
    IPv4TooManyParts,
    IPv4NonNumericPart,
    IPv4NonDecimalPart,
    IPv4OutOfRangePart,
    IPv6Unclosed,
    IPv6InvalidCompression,
    IPv6TooManyPieces,
    IPv6MultipleCompression,
    IPv6InvalidCodePoint,
    IPv6TooFewPieces,
    IPv4InIPv6TooManyPieces,
    IPv4InIPv6InvalidCodePoint,
    IPv4InIPv6OutOfRangePart,
    IPv4InIPv6TooFewParts,
    // URL parsing
    InvalidUrlUnit,
    SpecialSchemeMissingFollowingSolidus,
    MissingSchemeNonRelativeUrl,
    InvalidReverseSolidus,
    InvalidCredentials,
    HostMissing,
    PortOutOfRange,
    PortInvalid,
    FileInvalidWindowsDriveLetter,
    FileInvalidWindowsDriveLetterHost
};

constexpr std::string_view to_string(ValidationError e) {
    switch (e) {
        case ValidationError::DomainToAscii:
            return "DomainToAscii";
        case ValidationError::DomainToUnicode:
            return "DomainToUnicode";
        case ValidationError::HostInvalidCodePoint:
            return "HostInvalidCodePoint";
        case ValidationError::IPv4EmptyPart:
            return "IPv4EmptyPart";
        case ValidationError::IPv4TooManyParts:
            return "IPv4TooManyParts";
        case ValidationError::IPv4NonNumericPart:
            return "IPv4NonNumericPart";
        case ValidationError::IPv4NonDecimalPart:
            return "IPv4NonDecimalPart";
        case ValidationError::IPv4OutOfRangePart:
            return "IPv4OutOfRangePart";
        case ValidationError::IPv6Unclosed:
            return "IPv6Unclosed";
        case ValidationError::IPv6InvalidCompression:
            return "IPv6InvalidCompression";
        case ValidationError::IPv6TooManyPieces:
            return "IPv6TooManyPieces";
        case ValidationError::IPv6MultipleCompression:
            return "IPv6MultipleCompression";
        case ValidationError::IPv6InvalidCodePoint:
            return "IPv6InvalidCodePoint";
        case ValidationError::IPv6TooFewPieces:
            return "IPv6TooFewPieces";
        case ValidationError::IPv4InIPv6TooManyPieces:
            return "IPv4InIPv6TooManyPieces";
        case ValidationError::IPv4InIPv6InvalidCodePoint:
            return "IPv4InIPv6InvalidCodePoint";
        case ValidationError::IPv4InIPv6OutOfRangePart:
            return "IPv4InIPv6OutOfRangePart";
        case ValidationError::IPv4InIPv6TooFewParts:
            return "IPv4InIPv6TooFewParts";
        case ValidationError::InvalidUrlUnit:
            return "InvalidUrlUnit";
        case ValidationError::SpecialSchemeMissingFollowingSolidus:
            return "SpecialSchemeMissingFollowingSolidus";
        case ValidationError::MissingSchemeNonRelativeUrl:
            return "MissingSchemeNonRelativeUrl";
        case ValidationError::InvalidReverseSolidus:
            return "InvalidReverseSolidus";
        case ValidationError::InvalidCredentials:
            return "InvalidCredentials";
        case ValidationError::HostMissing:
            return "HostMissing";
        case ValidationError::PortOutOfRange:
            return "PortOutOfRange";
        case ValidationError::PortInvalid:
            return "PortInvalid";
        case ValidationError::FileInvalidWindowsDriveLetter:
            return "FileInvalidWindowsDriveLetter";
        case ValidationError::FileInvalidWindowsDriveLetterHost:
            return "FileInvalidWindowsDriveLetterHost";
    }

    return "Unknown error";
}

std::string_view description(ValidationError);

// This parser is current with the WHATWG URL specification as of 2026-06-30,
// https://github.com/whatwg/url/commit/37afb50be866ce38c7efd8f86deb5b6c0b7440ac
class UrlParser final {
public:
    std::optional<Url> parse(std::string input, std::optional<Url> base = std::nullopt);

    void set_on_error(std::function<void(ValidationError)> on_error) { on_error_ = std::move(on_error); }

private:
    enum class ParserState : std::uint8_t {
        SchemeStart,
        Scheme,
        NoScheme,
        SpecialRelativeOrAuthority,
        PathOrAuthority,
        Relative,
        RelativeSlash,
        SpecialAuthoritySlashes,
        SpecialAuthorityIgnoreSlashes,
        Authority,
        Host,
        Hostname,
        Port,
        File,
        FileSlash,
        FileHost,
        PathStart,
        Path,
        OpaquePath,
        Query,
        Fragment,
        Failure,
        Terminate
    };

    // Parse helpers
    [[nodiscard]] constexpr std::optional<char> peek() const {
        if (is_eof()) {
            return std::nullopt;
        }

        return input_[pos_];
    }

    [[nodiscard]] constexpr std::string_view remaining_from(std::size_t skip) const {
        return pos_ + skip >= input_.size() ? "" : input_.substr(pos_ + skip);
    }

    [[nodiscard]] constexpr bool is_eof() const { return pos_ >= input_.size(); }

    constexpr void advance(std::size_t n) { pos_ += n; }

    constexpr void back(std::size_t n) { pos_ -= n; }

    constexpr void reset() { pos_ = 0; }

    constexpr void reset(std::string_view input) {
        input_ = input;
        pos_ = 0;
    }

    // Main parser
    std::optional<Url> parse_basic(std::string input,
            std::optional<Url> base,
            std::optional<Url> url,
            std::optional<ParserState> state_override);

    void state_scheme_start();
    void state_scheme();
    void state_no_scheme();
    void state_special_relative_or_authority();
    void state_path_or_authority();
    void state_relative();
    void state_relative_slash();
    void state_special_authority_slashes();
    void state_special_authority_ignore_slashes();
    void state_authority();
    void state_host();
    void state_port();
    void state_file();
    void state_file_slash();
    void state_file_host();
    void state_path_start();
    void state_path();
    void state_opaque_path();
    void state_query();
    void state_fragment();

    void validation_error(ValidationError) const;

    // Host parsing
    [[nodiscard]] std::optional<Host> parse_host(std::string_view input, bool is_opaque = false) const;
    [[nodiscard]] bool ends_in_number(std::string_view) const;
    [[nodiscard]] std::optional<std::uint32_t> parse_ipv4(std::string_view) const;
    [[nodiscard]] std::optional<std::tuple<std::uint64_t, bool>> parse_ipv4_number(std::string_view) const;
    [[nodiscard]] std::optional<std::array<std::uint16_t, 8>> parse_ipv6(std::string_view) const;
    [[nodiscard]] std::optional<std::string> parse_opaque_host(std::string_view) const;
    [[nodiscard]] bool is_url_codepoint(std::uint32_t) const;

    // IDNA
    [[nodiscard]] std::optional<std::string> domain_to_ascii(std::string_view domain, bool be_strict) const;

    // Misc
    [[nodiscard]] bool starts_with_windows_drive_letter(std::string_view) const;
    void shorten_url_path(Url &) const;

    // Parser state
    std::string_view input_;
    std::size_t pos_{0};

    Url url_;
    std::optional<Url> base_;
    std::optional<ParserState> state_override_;

    ParserState state_ = ParserState::Failure;

    std::string buffer_;

    bool at_sign_seen_ = false;
    bool inside_brackets_ = false;
    bool password_token_seen_ = false;

    std::function<void(ValidationError)> on_error_;
};

} // namespace url

#endif
