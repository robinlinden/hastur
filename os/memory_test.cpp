// SPDX-FileCopyrightText: 2023-2026 Robin Lindén <dev@robinlinden.eu>
//
// SPDX-License-Identifier: BSD-2-Clause

#include "os/memory.h"

#include "etest/etest2.h"

#include <cstdint>
#include <optional>

#include <print>

#ifdef __linux__
#include <unistd.h>

#include <cassert>
#include <cstddef>
#include <iterator>
#include <vector>

#define HAS_PAGE_SIZE

namespace {

std::size_t get_page_size() {
    return sysconf(_SC_PAGE_SIZE);
}

} // namespace

#elifdef _MSC_VER

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cassert>
#include <cstddef>
#include <iterator>
#include <vector>

#define HAS_PAGE_SIZE

namespace {

std::size_t get_page_size() {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwPageSize;
}

} // namespace

#endif

// __amd64 => GNU C, _M_AMD64 => MSVC.
#if defined(__amd64) || defined(_M_AMD64)
#define AMD64
#endif

int main() {
    etest::Suite s{"os/memory"};

    s.add_test("ExecutableMemory, normal use", [](etest::IActions &a) {
        // MOV EAX, 42 ; b8 2a 0 0 0
        // RET         ; c3
        auto exec_memory = os::ExecutableMemory::allocate_containing({{0xb8, 0x2a, 0, 0, 0, 0xc3}});
        a.require(exec_memory.has_value());
#ifdef AMD64
        using Fn = std::int32_t (*)();
        auto get_42 = reinterpret_cast<Fn>(exec_memory->ptr());
        a.expect_eq(get_42(), 42);
#endif
    });

    s.add_test("ExecutableMemory, empty data", [](etest::IActions &a) {
        a.expect_eq(os::ExecutableMemory::allocate_containing({}), std::nullopt); //
    });

#ifdef HAS_PAGE_SIZE
    s.add_test("ExecutableMemory, page size edge cases", [](etest::IActions &a) {
        // MOV EAX, 42 ; b8 2a 0 0 0
        // RET         ; c3
        std::vector<std::uint8_t> data{{0xb8, 0x2a, 0, 0, 0, 0xc3}};
        auto page_size = get_page_size();
        data.insert(data.begin(), page_size - data.size(), 0x90); // NOP
        assert(data.size() == page_size);

        auto single_page_exec_memory = os::ExecutableMemory::allocate_containing(data);
        a.require(single_page_exec_memory.has_value());
        std::println(stderr, "1");
#ifdef AMD64
        using Fn = std::int32_t (*)();
        auto get_42 = reinterpret_cast<Fn>(single_page_exec_memory->ptr());
        a.expect_eq(get_42(), 42);
        std::println(stderr, "2");
#endif

        data.insert(data.begin(), 1, 0x90); // NOP
        assert(data.size() > page_size);
        auto two_page_exec_memory = os::ExecutableMemory::allocate_containing(data);
        a.require(two_page_exec_memory.has_value());
        std::println(stderr, "3");
#ifdef AMD64
        get_42 = reinterpret_cast<Fn>(two_page_exec_memory->ptr());
        a.expect_eq(get_42(), 42);
        std::println(stderr, "4");
#endif

        data.erase(data.begin(), std::next(data.begin(), 4));
        assert(data.size() < page_size);
        auto not_quite_one_page_exec_memory = os::ExecutableMemory::allocate_containing(data);
        std::println(stderr, "5");
        a.require(not_quite_one_page_exec_memory.has_value());
#ifdef AMD64
        get_42 = reinterpret_cast<Fn>(not_quite_one_page_exec_memory->ptr());
        a.expect_eq(get_42(), 42);
        std::println(stderr, "6");
#endif
    });

#endif

    return s.run();
}
