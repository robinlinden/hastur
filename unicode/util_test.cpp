// SPDX-FileCopyrightText: 2022-2026 Robin Lindén <dev@robinlinden.eu>
//
// SPDX-License-Identifier: BSD-2-Clause

#include "unicode/util.h"

#include "etest/etest2.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace std::literals;
using namespace unicode;

int main() {
    etest::Suite s{};

    s.add_test("utf8_byte_count", [](etest::IActions &a) {
        a.expect_eq(utf8_byte_count(0), 1);
        a.expect_eq(utf8_byte_count(0x7f), 1);

        a.expect_eq(utf8_byte_count(0x80), 2);
        a.expect_eq(utf8_byte_count(0x7ff), 2);

        a.expect_eq(utf8_byte_count(0x800), 3);
        a.expect_eq(utf8_byte_count(0xffff), 3);

        a.expect_eq(utf8_byte_count(0x100000), 4);
        a.expect_eq(utf8_byte_count(0x10ffff), 4);

        a.expect_eq(utf8_byte_count(0xd800), std::nullopt);
        a.expect_eq(utf8_byte_count(0xdfff), std::nullopt);
        a.expect_eq(utf8_byte_count(0x110000), std::nullopt);
    });

    s.add_test("to_utf8", [](etest::IActions &a) {
        a.expect_eq(to_utf8(0x002f), "/"sv);

        a.expect_eq(to_utf8(0x00a3), "£"sv);
        a.expect_eq(to_utf8(0x07f9), "߹"sv);

        a.expect_eq(to_utf8(0x0939), "ह"sv);
        a.expect_eq(to_utf8(0x20ac), "€"sv);
        a.expect_eq(to_utf8(0xd55c), "한"sv);
        a.expect_eq(to_utf8(0xfffd), "�"sv);

        a.expect_eq(to_utf8(0x10348), "𐍈"sv);

        a.expect_eq(to_utf8(0xd800), std::nullopt);
        a.expect_eq(to_utf8(0xdfff), std::nullopt);
        a.expect_eq(to_utf8(0x110000), std::nullopt);
    });

    s.add_test("is_surrogate", [](etest::IActions &a) {
        a.expect(!is_surrogate(0xD799));
        a.expect(!is_high_surrogate(0xD799));
        a.expect(!is_low_surrogate(0xD799));

        a.expect(is_surrogate(0xD800)); // First leading surrogate.
        a.expect(is_surrogate(0xDBFF)); // Last leading surrogate.
        a.expect(is_high_surrogate(0xD800));
        a.expect(is_high_surrogate(0xDBFF));

        a.expect(!is_low_surrogate(0xD800));
        a.expect(!is_low_surrogate(0xDBFF));

        a.expect(is_surrogate(0xDC00)); // First trailing surrogate.
        a.expect(is_surrogate(0xDFFF)); // Last trailing surrogate.
        a.expect(is_low_surrogate(0xDC00));
        a.expect(is_low_surrogate(0xDFFF));

        a.expect(!is_high_surrogate(0xDC00));
        a.expect(!is_high_surrogate(0xDFFF));
        a.expect(!is_high_surrogate(0xE000));
        a.expect(!is_low_surrogate(0xE000));
        a.expect(!is_surrogate(0xE000));
    });

    s.add_test("is_noncharacter", [](etest::IActions &a) {
        a.expect(!is_noncharacter(0xFDD0 - 1));

        for (std::uint32_t i = 0xFDD0; i <= 0xFDEF; ++i) {
            a.expect(is_noncharacter(i));
        }

        a.expect(!is_noncharacter(0xFDEF + 1));
        a.expect(!is_noncharacter(0xFFFE - 1));

        // Every 0x10000 pair of values ending in FFFE and FFFF are noncharacters.
        for (std::uint32_t i = 0xFFFE; i <= 0x10FFFE; i += 0x10000) {
            a.expect(!is_noncharacter(i - 1));
            a.expect(is_noncharacter(i));
            a.expect(is_noncharacter(i + 1));
            a.expect(!is_noncharacter(i + 2));
        }
    });

    s.add_test("utf8_to_utf32", [](etest::IActions &a) {
        a.expect_eq(utf8_to_utf32(""), std::uint32_t{0});

        a.expect_eq(utf8_to_utf32("/"sv), 0x002ful);

        a.expect_eq(utf8_to_utf32("Д"sv), 0x0414ul);

        a.expect_eq(utf8_to_utf32("ᛋ"sv), 0x16cbul);

        a.expect_eq(utf8_to_utf32("🫸"sv), 0x1faf8ul);

        // Pass several codepoints, it should just decode the first one
        a.expect_eq(utf8_to_utf32("🯷🯷🯷"sv), 0x1fbf7ul);
    });

    s.add_test("utf8_length", [](etest::IActions &a) {
        a.expect_eq(utf8_length("🮻"sv), 1ul);
        a.expect_eq(utf8_length("This string is 33 characters long"sv), 33ul);
        a.expect_eq(utf8_length("🤖🤖🤖"sv), 3ul);
        a.expect_eq(utf8_length("🆒🆒🆒🆒🆒🆒🆒!"sv), 8ul);

        // Incomplete 2-byte character. (U+00A3)
        a.expect_eq(utf8_length("\xc2\xa3"), 1ul);
        a.expect_eq(utf8_length("\xc2"), std::nullopt);

        // Incomplete 3-byte character. (U+20AC)
        a.expect_eq(utf8_length("\xe2\x82\xac"), 1ul);
        a.expect_eq(utf8_length("\xe2\x82"), std::nullopt);

        // Incomplete 4-byte character. (U+1F192)
        a.expect_eq(utf8_length("\xf0\x9f\x86\x92"), 1ul);
        a.expect_eq(utf8_length("\xf0\x9f\x86"), std::nullopt);

        // Initial byte implies 5-byte character, which is invalid.
        a.expect_eq(utf8_length("\xfa\xaa\xaa\xaa\xaa"), std::nullopt);
    });

    s.add_test("utf8_code_point_byte_count", [](etest::IActions &a) {
        a.expect_eq(utf8_character_byte_count('\0'), 1);
        a.expect_eq(utf8_character_byte_count('\x7F'), 1);

        // Overlong encodings.
        a.expect_eq(utf8_character_byte_count('\xC0'), std::nullopt);
        a.expect_eq(utf8_character_byte_count('\xC1'), std::nullopt);

        a.expect_eq(utf8_character_byte_count('\xC2'), 2);
        a.expect_eq(utf8_character_byte_count('\xDF'), 2);

        // Continuation bytes.
        for (std::uint32_t byte = 0x80; byte <= 0xBF; ++byte) {
            a.expect_eq(utf8_character_byte_count(static_cast<char>(byte)), std::nullopt);
        }

        a.expect_eq(utf8_character_byte_count('\xE0'), 3);
        a.expect_eq(utf8_character_byte_count('\xEF'), 3);
        a.expect_eq(utf8_character_byte_count('\xF0'), 4);
        a.expect_eq(utf8_character_byte_count('\xF4'), 4);

        // Too-large values, or 5/6-byte sequences.
        for (std::uint32_t byte = 0xF5; byte <= 0xFF; ++byte) {
            a.expect_eq(utf8_character_byte_count(static_cast<char>(byte)), std::nullopt);
        }
    });

    s.add_test("CodePointView", [](etest::IActions &a) {
        auto into_code_points = [](std::string_view sv) {
            std::vector<std::uint32_t> code_points;
            for (auto cp : CodePointView{sv}) {
                code_points.push_back(cp);
            }
            return code_points;
        };

        // 3x ROBOT FACE
        a.expect_eq(into_code_points("🤖🤖🤖"sv), std::vector<std::uint32_t>{0x1f916, 0x1f916, 0x1f916});

        // GOTHIC LETTER HWAIR.
        a.expect_eq(into_code_points("\xf0\x90\x8d\x88"sv), std::vector<std::uint32_t>{0x10348});

        // Boring ASCII.
        a.expect_eq(into_code_points("abcd"sv), std::vector<std::uint32_t>{'a', 'b', 'c', 'd'});

        // REGISTERED SIGN
        a.expect_eq(into_code_points("\xc2\xae"sv), std::vector<std::uint32_t>{0xae});

        // BUGINESE END OF SECTION
        a.expect_eq(into_code_points("\xe1\xa8\x9f"sv), std::vector<std::uint32_t>{0x1a1f});

        {
            // Postfix increment.
            unicode::CodePointView postfix_inc{"ab"};
            auto it = postfix_inc.begin();
            a.expect_eq(*it, std::uint32_t{'a'});
            a.expect_eq(*(it++), std::uint32_t{'a'});
            a.expect_eq(*it, std::uint32_t{'b'});
            a.expect_eq(++it, postfix_inc.end());
        }
    });

    s.add_test("utf16_surrogate_pair_to_code_point", [](etest::IActions &a) {
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xD800, 0xDC00), 0x10000U);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xDBFF, 0xDFFF), 0x10FFFFU);

        // Invalid pairs.
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xD800, 0xDBFF), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xDBFF, 0xDBFF), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xDC00, 0xD800), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xDFFF, 0xDBFF), std::nullopt);

        // Non-surrogate pairs.
        a.expect_eq(utf16_surrogate_pair_to_code_point(0x0000, 0x0000), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0x0000, 0xFFFF), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xFFFF, 0x0000), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0xFFFF, 0xFFFF), std::nullopt);
        a.expect_eq(utf16_surrogate_pair_to_code_point(0x42, 0x42), std::nullopt);
    });

    s.add_test("utf16_to_utf8", [](etest::IActions &a) {
        a.expect_eq(utf16_to_utf8(0x002f), "/"sv);

        a.expect_eq(utf16_to_utf8(0x00a3), "£"sv);
        a.expect_eq(utf16_to_utf8(0x07f9), "߹"sv);

        a.expect_eq(utf16_to_utf8(0x0939), "ह"sv);
        a.expect_eq(utf16_to_utf8(0x20ac), "€"sv);
        a.expect_eq(utf16_to_utf8(0xd55c), "한"sv);
        a.expect_eq(utf16_to_utf8(0xfffd), "�"sv);

        // Lone surrogates.
        a.expect_eq(utf16_to_utf8(0xD800), std::nullopt);
        a.expect_eq(utf16_to_utf8(0xDBFF), std::nullopt);
        a.expect_eq(utf16_to_utf8(0xDC00), std::nullopt);
        a.expect_eq(utf16_to_utf8(0xDFFF), std::nullopt);
    });

    return s.run();
}
