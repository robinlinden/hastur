// SPDX-FileCopyrightText: 2023-2026 Robin Lindén <dev@robinlinden.eu>
//
// SPDX-License-Identifier: BSD-2-Clause

#ifndef IDNA_PUNYCODE_H_
#define IDNA_PUNYCODE_H_

#include "unicode/util.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

namespace idna {

// https://datatracker.ietf.org/doc/html/rfc3492
class Punycode {
public:
    // https://datatracker.ietf.org/doc/html/rfc3492#section-6.2
    static constexpr std::optional<std::string> to_utf8(std::string_view encoded) {
        if (encoded.size() > 4096) {
            return std::nullopt;
        }

        std::int32_t n = kInitialN;
        std::int32_t i = 0;
        std::int32_t bias = kInitialBias;
        std::u32string output{};

        if (auto last_delimiter = encoded.find_last_of(kDelimiter); last_delimiter != std::string_view::npos) {
            // No need to turn these into code points, since they are all ASCII.
            for (auto cp : encoded.substr(0, last_delimiter)) {
                output.push_back(cp);
            }

            encoded.remove_prefix(last_delimiter + 1);

            if (std::ranges::any_of(output, std::not_fn(&is_basic_code_point))) {
                return std::nullopt;
            }
        }

        auto input = encoded.begin();
        while (input != encoded.end()) {
            std::int32_t oldi = i;
            std::int32_t w = 1;
            for (std::int32_t k = kBase; true; k += kBase) {
                if (input == encoded.end()) {
                    return std::nullopt;
                }

                auto digit = digit_value(*input++).value_or(-1);
                if (digit == -1) {
                    return std::nullopt;
                }

                auto increment = checked_multiply(digit, w);
                if (!increment.has_value()) {
                    return std::nullopt;
                }

                auto next_i = checked_add(i, *increment);
                if (!next_i.has_value()) {
                    return std::nullopt;
                }

                i = *next_i;
                std::int32_t t = [&] {
                    if (k <= bias) {
                        return kTMin;
                    }

                    if (k >= bias + kTMax) {
                        return kTMax;
                    }

                    return k - bias;
                }();

                if (digit < t) {
                    break;
                }

                // Can't fail due to earlier error-handling.
                auto next_w = checked_multiply(w, kBase - t);
                assert(next_w.has_value());
                w = *next_w;
            }

            bias = adapt(i - oldi, static_cast<std::int32_t>(output.size()) + 1, oldi == 0);
            auto next_n = checked_add(n, i / (static_cast<std::int32_t>(output.size()) + 1));
            if (!next_n.has_value()) {
                return std::nullopt;
            }

            n = *next_n;
            i %= output.size() + 1;
            output.insert(output.begin() + i, n);

            // Can't fail due to the input size limit.
            auto next_i = checked_add(i, 1);
            assert(next_i.has_value());
            i = *next_i;
        }

        return unicode_to_utf8(output);
    }

    static constexpr std::optional<std::string> to_punycode(std::string_view utf8_text) {
        auto code_points = utf8_to_unicode(utf8_text);
        return to_punycode(code_points);
    }

    // https://datatracker.ietf.org/doc/html/rfc3492#section-6.3
    static constexpr std::optional<std::string> to_punycode(std::u32string_view input) {
        if (input.size() > 4096) {
            return std::nullopt;
        }

        std::string out;

        char32_t n = kInitialN;
        std::int32_t delta = 0;
        std::int32_t bias = kInitialBias;
        std::size_t h = 0;

        for (std::uint32_t c : input) {
            if (unicode::is_ascii(c)) {
                ++h;
                out.push_back(static_cast<char>(c));
            }
        }

        std::size_t b = h;
        if (b > 0) {
            out.push_back(kDelimiter);
        }

        while (h < input.size()) {
            char32_t m = kHighestBasicCodePoint;
            for (auto code_point : input) {
                if (code_point >= n && code_point < m) {
                    m = code_point;
                }
            }

            // Not possible due to the input size limit.
            assert(h + 1 <= static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()));

            auto encoded_delta = checked_multiply(static_cast<std::int32_t>(m - n), static_cast<std::int32_t>(h + 1));
            if (!encoded_delta.has_value()) {
                return std::nullopt;
            }

            auto next_delta = checked_add(delta, *encoded_delta);
            if (!next_delta.has_value()) {
                return std::nullopt;
            }

            delta = *next_delta;
            n = m;

            for (auto c : input) {
                if (c < n) {
                    auto incremented_delta = checked_add(delta, 1);
                    if (!incremented_delta.has_value()) {
                        return std::nullopt;
                    }

                    delta = *incremented_delta;
                }

                if (c == n) {
                    std::int32_t q = delta;
                    for (std::int32_t k = kBase;; k += kBase) {
                        std::int32_t t = [&] {
                            if (k <= bias) {
                                return kTMin;
                            }

                            if (k >= bias + kTMax) {
                                return kTMax;
                            }

                            return k - bias;
                        }();

                        if (q < t) {
                            break;
                        }

                        out.push_back(digit_to_char(t + ((q - t) % (kBase - t))));
                        q = (q - t) / (kBase - t);
                    }

                    out.push_back(digit_to_char(q));
                    bias = adapt(delta, static_cast<std::int32_t>(h + 1), h == b);
                    delta = 0;
                    ++h;
                }
            }

            // Can't fail due to earlier error-handling.
            auto incremented_delta = checked_add(delta, 1);
            assert(incremented_delta.has_value());
            delta = *incremented_delta;
            ++n;
        }

        return out;
    }

private:
    // Parameter values for Punycode
    // https://datatracker.ietf.org/doc/html/rfc3492#section-5
    static constexpr std::int32_t kBase = 36;
    static constexpr std::int32_t kTMin = 1;
    static constexpr std::int32_t kTMax = 26;
    static constexpr std::int32_t kSkew = 38;
    static constexpr std::int32_t kDamp = 700;
    static constexpr std::int32_t kInitialBias = 72;
    static constexpr std::int32_t kInitialN = 128;

    static constexpr char32_t kHighestBasicCodePoint = 0x10FFFF;

    static constexpr bool is_basic_code_point(char32_t cp) { return cp < 0x80; }

    static constexpr char32_t kDelimiter = '-';

    static constexpr std::optional<std::int32_t> digit_value(char32_t cp) {
        if (cp >= 'A' && cp <= 'Z') {
            return cp - 'A';
        }

        if (cp >= 'a' && cp <= 'z') {
            return cp - 'a';
        }

        if (cp >= '0' && cp <= '9') {
            return cp - '0' + 26;
        }

        return std::nullopt;
    }

    static constexpr std::uint32_t magnitude(std::int32_t value) {
        if (value >= 0) {
            return static_cast<std::uint32_t>(value);
        }

        return static_cast<std::uint32_t>(-(value + 1)) + 1;
    }

    // TODO(robinlinden): Switch to things like std::ckd_add, and std::ckd_mul when available.
    static constexpr std::optional<std::int32_t> checked_add(std::int32_t lhs, std::int32_t rhs) {
        auto lhs_magnitude = magnitude(lhs);
        auto rhs_magnitude = magnitude(rhs);
        constexpr auto kPositiveLimit = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
        constexpr auto kNegativeLimit = magnitude(std::numeric_limits<std::int32_t>::min());

        if ((lhs < 0) == (rhs < 0)) {
            auto limit = lhs < 0 ? kNegativeLimit : kPositiveLimit;
            if (rhs_magnitude > limit - lhs_magnitude) {
                return std::nullopt;
            }

            return from_magnitude(lhs_magnitude + rhs_magnitude, lhs < 0);
        }

        if (lhs_magnitude >= rhs_magnitude) {
            return from_magnitude(lhs_magnitude - rhs_magnitude, lhs < 0);
        }

        return from_magnitude(rhs_magnitude - lhs_magnitude, rhs < 0);
    }

    static constexpr std::optional<std::int32_t> checked_multiply(std::int32_t lhs, std::int32_t rhs) {
        auto lhs_magnitude = magnitude(lhs);
        auto rhs_magnitude = magnitude(rhs);
        bool negative = (lhs < 0) != (rhs < 0);
        constexpr auto kPositiveLimit = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
        constexpr auto kNegativeLimit = magnitude(std::numeric_limits<std::int32_t>::min());
        auto limit = negative ? kNegativeLimit : kPositiveLimit;

        if (rhs_magnitude != 0 && lhs_magnitude > limit / rhs_magnitude) {
            return std::nullopt;
        }

        return from_magnitude(lhs_magnitude * rhs_magnitude, negative);
    }

    static constexpr std::optional<std::int32_t> from_magnitude(std::uint32_t value, bool negative) {
        constexpr auto kPositiveLimit = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
        constexpr auto kNegativeLimit = magnitude(std::numeric_limits<std::int32_t>::min());

        if (negative) {
            if (value > kNegativeLimit) {
                return std::nullopt;
            }

            if (value == kNegativeLimit) {
                return std::numeric_limits<std::int32_t>::min();
            }

            return -static_cast<std::int32_t>(value);
        }

        if (value > kPositiveLimit) {
            return std::nullopt;
        }

        return static_cast<std::int32_t>(value);
    }

    static constexpr char digit_to_char(std::uint32_t digit) {
        if (digit < 26) {
            return static_cast<char>(digit + 'a');
        }

        assert(unicode::is_ascii(digit + '0' - 26));
        return static_cast<char>(digit + '0' - 26);
    }

    // https://datatracker.ietf.org/doc/html/rfc3492#section-6.1
    static constexpr std::int32_t adapt(std::int32_t delta, std::int32_t numpoints, bool firsttime) {
        delta = firsttime ? delta / kDamp : delta / 2;
        delta += delta / numpoints;

        std::int32_t k = 0;
        while (delta > ((kBase - kTMin) * kTMax) / 2) {
            delta /= kBase - kTMin;
            k += kBase;
        }

        return k + ((kBase - kTMin + 1) * delta) / (delta + kSkew);
    }

    static constexpr std::optional<std::string> unicode_to_utf8(std::u32string const &code_points) {
        std::string result;
        for (auto const code_point : code_points) {
            auto cp = unicode::to_utf8(code_point);
            if (!cp.has_value()) {
                return std::nullopt;
            }

            result += *cp;
        }

        return result;
    }

    static constexpr std::u32string utf8_to_unicode(std::string_view utf8_text) {
        std::u32string result;
        auto u32_view = unicode::CodePointView{utf8_text};
        for (auto const code_point : u32_view) {
            result += char32_t{code_point};
        }

        return result;
    }
};

} // namespace idna

#endif
