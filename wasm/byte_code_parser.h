// SPDX-FileCopyrightText: 2023-2026 Robin Lindén <dev@robinlinden.eu>
//
// SPDX-License-Identifier: BSD-2-Clause

#include "wasm/wasm.h"

#include <cstdint>
#include <expected>
#include <iosfwd>
#include <string_view>

namespace wasm {

enum class ModuleParseError : std::uint8_t {
    UnexpectedEof,
    InvalidMagic,
    UnsupportedVersion,
    InvalidSectionId,
    InvalidSize,
    InvalidCustomSection,
    InvalidTypeSection,
    InvalidImportSection,
    InvalidFunctionSection,
    InvalidTableSection,
    InvalidMemorySection,
    InvalidGlobalSection,
    InvalidExportSection,
    InvalidStartSection,
    InvalidCodeSection,
    InvalidDataSection,
    InvalidDataCountSection,
    InvalidTagSection,
    UnhandledSection,
};

constexpr std::string_view to_string(ModuleParseError e) {
    switch (e) {
        case ModuleParseError::UnexpectedEof:
            return "Unexpected end of file";
        case ModuleParseError::InvalidMagic:
            return "Invalid magic number";
        case ModuleParseError::UnsupportedVersion:
            return "Unsupported version";
        case ModuleParseError::InvalidSectionId:
            return "Invalid section id";
        case ModuleParseError::InvalidSize:
            return "Invalid section size";
        case ModuleParseError::InvalidCustomSection:
            return "Invalid custom section";
        case ModuleParseError::InvalidTypeSection:
            return "Invalid type section";
        case ModuleParseError::InvalidImportSection:
            return "Invalid import section";
        case ModuleParseError::InvalidFunctionSection:
            return "Invalid function section";
        case ModuleParseError::InvalidTableSection:
            return "Invalid table section";
        case ModuleParseError::InvalidMemorySection:
            return "Invalid memory section";
        case ModuleParseError::InvalidGlobalSection:
            return "Invalid global section";
        case ModuleParseError::InvalidExportSection:
            return "Invalid export section";
        case ModuleParseError::InvalidStartSection:
            return "Invalid start section";
        case ModuleParseError::InvalidCodeSection:
            return "Invalid code section";
        case ModuleParseError::InvalidDataSection:
            return "Invalid data section";
        case ModuleParseError::InvalidDataCountSection:
            return "Invalid data count section";
        case ModuleParseError::InvalidTagSection:
            return "Invalid tag section";
        case ModuleParseError::UnhandledSection:
            return "Unhandled section";
    }
    return "Unknown error";
}

class ByteCodeParser {
public:
    static std::expected<Module, ModuleParseError> parse_module(std::istream &);
    static std::expected<Module, ModuleParseError> parse_module(std::istream &&is) { return parse_module(is); }
};

} // namespace wasm
